"""Generate and verify native installation and transaction witnesses."""

from __future__ import annotations

import argparse
import json
import shutil
import struct
import subprocess
import zlib
from collections.abc import Callable
from contextlib import AbstractContextManager
from pathlib import Path
from types import SimpleNamespace
from typing import Any, cast

from prepare import (
    armed_authority,
    changed_library_title,
    clear_ram_images,
    free_tail,
    prepare,
    reserve_bank_tail,
)
from recovery_verify import (
    home_string,
    installed_recovery,
    nibbles,
    require,
    require_stock_pc,
    symbol_offsets,
    verify_flash,
    verify_restart,
)
from reservation import packager, reader

LIBRARY_ID = 1703
IDENTITY_LIBRARY_ID = 1704
BATCH_APPEND_BYTES = 0x1FEF8
JOURNAL_SLOT = 0x160105
AUTHORITY_SLOT = JOURNAL_SLOT + 4124
TARGET = 0x140000


def fixture(
    *, journal_slot: int = JOURNAL_SLOT, authority_slot: int = AUTHORITY_SLOT
) -> tuple[bytes, bytes, dict[str, Any]]:
    pack = packager()
    # Empty configuration: installable through Stock without an application callback.
    # Two owned PIC stubs (BX LR), never invoked by the empty configuration.
    # Their descriptors exercise the same command-layout path as real recovery.
    image = pack.bind_image(
        bytes.fromhex("1eff2fe1") + bytes(12) + b"HPCBIND1" + bytes(8) + b"HPCROOT1" + bytes(40),
        16,
        journal_slot,
        authority_slot,
    )
    program = pack._recovery_program(pack.package(image, len(image), model="hp50g"))
    empty = pack.immediate(0x2D9D) + pack.immediate(0x312B)
    library = pack._configuration_library(empty, LIBRARY_ID, (program,) + (empty,) * 5 + (program,))
    layout = pack.recovery_layout(
        library,
        (
            ("recovery", 0, image, 16, False),
            ("admission", 6, image, 16, False),
        ),
        identity_offset=32,
    )
    library = pack.seal_recovery_identity(library, layout["identity_object_nibble"])
    obj = nibbles(library[8:])
    span = 5 + int(obj[5:10][::-1], 16)
    allocated = (span + 15) & ~7
    body = obj[:span] + "f" * (allocated - span - 8)
    record = b"\x53" + ((allocated - 2) | 0x100000).to_bytes(3, "little")
    record += bytes(int(body[i], 16) | int(body[i + 1], 16) << 4 for i in range(0, len(body), 2))
    return library, record, layout


def fixture_identity() -> bytes:
    library, _, layout = fixture()
    obj = nibbles(library[8:])
    at = layout["identity_object_nibble"]
    return bytes(int(obj[i : i + 2][::-1], 16) for i in range(at, at + 96, 2))


def generate_fixture(output: Path) -> None:
    output.mkdir(parents=True, exist_ok=True)
    library, record, layout = fixture()
    (output / "expected-library.hp").write_bytes(library)
    (output / "expected-library.h").write_text(
        "/* Generated native fixture; not a production installation root. */\n"
        "static const unsigned char expected_library[] = {\n    "
        + ", ".join(str(byte) for byte in record)
        + "\n};\n"
        + "static const unsigned char expected_identity[] = {"
        + ", ".join(str(byte) for byte in fixture_identity())
        + "};\n"
        + f"#define EXPECTED_RECOVERY_BINDING {layout['recovery_binding_nibble']}u\n"
        + f"#define EXPECTED_ADMISSION_BINDING {layout['admission_binding_nibble']}u\n"
        + f"#define EXPECTED_IDENTITY_NIBBLE {layout['identity_object_nibble']}u\n"
        + f"#define BATCH_APPEND_BYTES {BATCH_APPEND_BYTES}u\n"
        + f"#define EXPECTED_JOURNAL_SLOT {JOURNAL_SLOT}u\n"
        + f"#define EXPECTED_AUTHORITY_SLOT {AUTHORITY_SLOT}u\n"
        + f"#define EXPECTED_TARGET {TARGET}u\n"
        + f"#define EXPECTED_LIBRARY_ID {LIBRARY_ID}u\n"
        + f"#define EXPECTED_IDENTITY_LIBRARY {IDENTITY_LIBRARY_ID}u\n"
    )


def verify_placement(
    before: Path,
    after: Path,
    build: Path,
    nm: str | Path,
    base: int,
    *,
    existing: bool,
    make_fixture: Callable[..., tuple[bytes, bytes, dict[str, Any]]] = fixture,
    image: str = "installation",
) -> None:
    """Check selection independently from native allocation headers."""
    _, record, _ = make_fixture()
    flash = (before / "flash").read_bytes()
    if existing:
        expected = (0xFFFFFFFA, 0xFFFFFFFF)  # EXISTS, unchanged output
    else:
        candidates = []
        for bank in range(0x140000, 0x200000, 0x20000):
            at, end = bank + 0x105, bank + 0x20000
            while at < end and flash[at] != 255:
                require(flash[at] in (0, 0x53), "Unexpected native allocation")
                extent = (int.from_bytes(flash[at + 1 : at + 4], "little") & 0xFFFFF) + 2
                require(
                    extent >= 8 and extent % 4 == 0 and at + extent // 2 < end,
                    "Invalid native allocation extent",
                )
                at += extent // 2
            require(flash[at:end] == b"\xff" * (end - at), "Non-erased native free tail")
            if end - at > len(record):
                candidates.append(at)
        require(candidates, "Fixture has no room for planned library")
        expected = (0, candidates[0])
    symbols = symbol_offsets(build / (image + ".elf"), nm)
    ram = (after / "sram").read_bytes()
    require(
        struct.unpack_from("<2I", ram, base + symbols["placement_result"]) == expected,
        "Native cross-port installation plan differs",
    )
    require((after / "flash").read_bytes() == flash, "Placement planning changed Flash")


def verify_preparation(
    before: Path,
    after: Path,
    build: Path,
    nm: str | Path,
    base: int,
    *,
    existing: bool,
    make_fixture: Callable[..., tuple[bytes, bytes, dict[str, Any]]] = fixture,
    image: str = "installation",
    creation: bool = False,
) -> None:
    symbols = symbol_offsets(build / (image + ".elf"), nm)
    ram = (after / "sram").read_bytes()
    result, library, journal, authority = struct.unpack_from(
        "<4I", ram, base + symbols["preparation_result"]
    )
    _, original, _ = make_fixture()
    at = base + symbols["prepared_library"]
    actual = ram[at : at + len(original)]
    flash = (before / "flash").read_bytes()
    require((after / "flash").read_bytes() == flash, "Draft preparation changed Flash")
    if existing:
        require(
            (result, library, journal, authority) == (0xFFFFFFFA,) + (0xFFFFFFFF,) * 3,
            "Conflicting draft published installation coordinates",
        )
        require(actual == b"\xa5" * len(original), "Conflicting draft changed staging")
        if creation:
            require(
                struct.unpack_from("<I", ram, base + symbols["preparation_creation_slot"])[0]
                == 0xFFFFFFFF,
                "Conflicting draft published a claim coordinate",
            )
        return
    require(result == 0, "Native draft preparation failed")
    extra = {}
    if creation:
        extra["claim_slot"] = struct.unpack_from(
            "<I", ram, base + symbols["preparation_creation_slot"]
        )[0]
    _, expected, _ = make_fixture(journal_slot=journal, authority_slot=authority, **extra)
    require(actual == expected, "Native draft differs from independently rebound package")
    tails = {}
    for bank in range(0x140000, 0x200000, 0x20000):
        pos, end = bank + 0x105, bank + 0x20000
        while pos < end and flash[pos] != 255:
            require(flash[pos] in (0, 0x53), "Unexpected allocation before draft space")
            extent = (int.from_bytes(flash[pos + 1 : pos + 4], "little") & 0xFFFFF) + 2
            require(extent >= 8 and extent % 4 == 0 and pos + extent // 2 < end, "Invalid extent")
            pos += extent // 2
        require(flash[pos:end] == b"\xff" * (end - pos), "Draft tail is not erased")
        tails[bank] = pos
    extents = [(library, len(expected)), (journal, 4124), (authority, 32)]
    if creation:
        extents.append((extra["claim_slot"], 240))
    for pos, size in extents:
        bank = pos & ~0x1FFFF
        require(bank in tails and pos == tails[bank], "Draft allocation leaves a hole or overlaps")
        require(pos % 4 == 1 and pos + size < bank + 0x20000, "Draft allocation leaves bank")
        require(pos + size <= TARGET or pos >= TARGET + 4096, "Draft overlaps target sector")
        tails[bank] += size


def verify_execution(
    ram: bytes,
    initialized: bytes,
    symbols: dict[str, int],
    package: bytes,
    result: int,
    slot: int,
    *,
    fresh_copy: bool = False,
) -> int:
    require(len(ram) == 0x80000, "Expected complete hp4950 SRAM")
    matches = []
    position = 0
    while (position := ram.find(struct.pack("<I", 0x48504944), position)) >= 0:
        base = position - symbols["installation_result"]
        if (
            base >= 0
            and base + symbols["__image_end"] <= len(ram)
            and ram[base : base + len(initialized)] == initialized
        ):
            matches.append((base, struct.unpack_from("<8I", ram, position)))
        position += 1
    require(len(matches) == 1, "Installation execution image is missing or ambiguous")
    base, values = matches[0]
    require(
        values[1:3] == (result & 0xFFFFFFFF, slot),
        "Unexpected native installation result",
    )
    require(
        values[3:5] == values[5:7],
        "Installation witness did not restore Flash mappings",
    )
    verify_owned_image(ram, initialized, symbols, package, base, fresh_copy=fresh_copy)
    return base


def verify_owned_image(
    ram: bytes,
    initialized: bytes,
    symbols: dict[str, int],
    package: bytes,
    base: int,
    *,
    fresh_copy: bool = False,
) -> None:
    require(
        len(ram) == 0x80000 and 0 <= base <= len(ram) - symbols["__image_end"],
        "Execution image leaves the captured RAM",
    )
    require(
        ram[base : base + len(initialized)] == initialized,
        "Initialized execution image differs",
    )
    for name in ("admission_stack_low", "admission_stack_high"):
        require(
            struct.unpack_from("<2I", ram, base + symbols[name]) == (0x51A7B09D,) * 2,
            "Installation witness stack guard corrupted",
        )
    require(package[:8] == b"HPHP49-C", "Invalid installation package")
    program = nibbles(package[8:])
    require(len(program) >= 20, "Incomplete installation program")
    end = 10 + int(program[10:15][::-1], 16)
    reserve = symbols["__image_end"] * 2 + 15
    require(reserve + 15 < end <= len(program), "Invalid installation CODE extent")
    prefix = (
        program[: 15 + len(packager().entry((len(initialized) + 7) & ~7, 0, fresh_copy=True))]
        if fresh_copy
        else program[: end - reserve]
    )
    packed_ram = nibbles(ram)
    owners = [
        i
        for i in range(len(packed_ram))
        if packed_ram.startswith(prefix, i)
        and i + len(prefix) <= base * 2
        and (not fresh_copy or base * 2 <= i + len(prefix) + 15)
        and (base + symbols["__image_end"]) * 2 <= i + end
    ]
    require(len(owners) == 1, "Installation execution is not inside one owning CODE object")


def verify_probe(
    before: Path,
    after: Path,
    build: Path,
    nm: str | Path,
    result: int,
    slot: int,
    *,
    image: str = "installation",
    expected_flash: bytes | bytearray | None = None,
    fresh_copy: bool = False,
    baseline_results: int = 0,
) -> int:
    require_stock_pc(after)
    require(
        ((before / "flash").read_bytes() if expected_flash is None else expected_flash)
        == (after / "flash").read_bytes(),
        "Installation witness changed unexpected Flash bytes",
    )
    read, original = reader(after), reader(before)
    require(
        original(0x806FD) - original(0x806F8) == 5 * (baseline_results + 1),
        "Unexpected baseline stack depth",
    )
    require(read(0x806FD) - read(0x806F8) == 10, "Expected exactly one predicate result")
    pointer = read(read(0x806F8))
    require(
        read(pointer) == 0x2933 and pointer == (0x2F94C if result >= 0 else 0x2F937),
        "Installation predicate returned the wrong real-valued result",
    )
    count = read(0x8611D, 3)
    require(
        0 < count < 128 and count == original(0x8611D, 3),
        "Installation changed catalog count",
    )
    require(
        all(read(0x86120 + i * 16, 16) == original(0x86120 + i * 16, 16) for i in range(count)),
        "Read-only installation witness changed the catalog",
    )
    ram = (after / "sram").read_bytes()
    symbols = symbol_offsets(build / (image + ".elf"), nm)
    base = verify_execution(
        ram,
        (build / (image + ".bin")).read_bytes(),
        symbols,
        (build / (image + ".hp")).read_bytes(),
        result,
        slot,
        fresh_copy=fresh_copy,
    )
    if image in ("installation-transaction", "installation-identity"):
        require(
            struct.unpack_from("<3I", ram, base + symbols["transaction_pair"])
            == ((JOURNAL_SLOT, AUTHORITY_SLOT, TARGET) if result >= 0 else (0, 0, 0)),
            "Installed transaction coordinates differ from the owned fixture",
        )
    return base


def installed_baseline(
    args: argparse.Namespace,
    clean: Path,
    root: Path,
    *,
    transfer: Callable[..., None],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    target: int | None = TARGET,
    user_startup: bool = False,
    library_id: int = LIBRARY_ID,
    package: str = "expected-library.hp",
) -> tuple[Path, int, int]:
    build = args.build
    setup = SimpleNamespace(**(vars(args) | {"flash_busy_reads": 0}))
    installed = root / "installed"
    commands = ["-95 CF HOME CLEAR"]
    if user_startup:
        commands += [
            """ "untouched" 'HPCKEEP' STO "user" 'HPCBOOT' STO""",
            r"""\{171} HPCBOOT "S" + 'HPCBOOT' STO \{187} 'STARTUP' STO""",
        ]
    commands.append("'TESTLIB' RCL 2 STO 'TESTLIB' PURGE")
    transfer(
        setup,
        installed,
        clean,
        build,
        "TESTLIB",
        execute=False,
        package_name=package,
        remote_commands=commands,
    )
    baseline = root / "baseline"
    baseline.mkdir()
    shutil.copytree(installed / "state", baseline / "state")
    with emulator(
        setup, baseline, "10000 capture home\n12000 finish-install\n", ["--reset"]
    ) as child:
        completed(child, 90)
    before = baseline / "state"
    require_stock_pc(before)
    slot, size = installed_recovery(
        (before / "flash").read_bytes(),
        (build / package).read_bytes(),
        library_id,
        target,
        read=reader(before),
    )
    return before, slot, size


def verify_user_startup(state: Path, boots: int) -> None:
    read = reader(state)
    require(home_string(read, b"HPCKEEP") == b"untouched", "Recovery changed unrelated HOME data")
    require(
        home_string(read, b"HPCBOOT") == b"user" + b"S" * boots,
        "Expected the user's own STARTUP exactly once per completed boot",
    )


def batch_library(
    model: str, images: dict[str, bytearray], symbols: dict[str, dict[str, int]], binding: bytes
) -> bytes:
    """Seal the real replay and staging commands into a native library.

    Native configuration dispatches hidden command zero. Command six can
    stage the bound transaction on explicit invocation. Neither command
    needs a HOME program or a second copy of the executable.
    """
    pack = packager()
    empty = pack.immediate(0x2D9D) + pack.immediate(0x312B)
    word = pack.immediate
    # Use the same UserRPL delimiters and DROP entry as the guarded
    # configuration. Consume only the Boolean returned by the predicate.
    startup = (
        word(0x2D9D)
        + word(0x389B9)
        + word(0x2E92)
        + word(LIBRARY_ID, 3)
        + word(0, 3)
        + word(0x3DC3B)
        + word(0x389D4)
        + word(0x312B)
    )
    admission = images[""]
    identity = symbols[""]["reclaim_identity"]
    coordinates = symbols[""]["reclaim_layout"]

    def build() -> tuple[bytes, dict[str, Any]]:
        def command(suffix: str) -> str:
            return cast(
                str,
                pack._recovery_program(
                    pack.package(
                        bytes(images[suffix]),
                        symbols[suffix]["__image_end"],
                        model=model,
                        fresh_copy=True,
                    )
                ),
            )

        library = pack._configuration_library(
            startup, LIBRARY_ID, (command("-replay"),) + (empty,) * 5 + (command(""),)
        )
        layout = pack.recovery_layout(
            library,
            (
                ("recovery", 0, images["-replay"], symbols["-replay"]["reclaim_binding"], True),
                ("admission", 6, admission, symbols[""]["reclaim_binding"], True),
            ),
            identity_offset=identity,
        )
        return library, layout

    # Layout depends on CODE extents, not field values. Derive it from the
    # actual command links, then seal the final layout and both full bindings.
    _, layout = build()
    require(admission[coordinates : coordinates + 12] == bytes([255]) * 12, "Bad layout slot")
    struct.pack_into(
        "<3I",
        admission,
        coordinates,
        layout["record_bytes"],
        layout["recovery_binding_nibble"],
        layout["admission_binding_nibble"],
    )
    library, final = build()
    require(final == layout, "Batch command layout moved")
    library = pack.seal_recovery_identity(library, layout["identity_object_nibble"])
    data = nibbles(library[8:])
    for key in ("recovery_binding_nibble", "admission_binding_nibble"):
        at = layout[key] - 8
        require(data[at : at + len(binding) * 2] == nibbles(binding), "Batch binding differs")
    at = layout["identity_object_nibble"]
    admission[identity : identity + 48] = bytes(
        int(data[i : i + 2][::-1], 16) for i in range(at, at + 96, 2)
    )
    return cast(bytes, library)


def bind_batch(
    args: argparse.Namespace, root: Path, flash: bytes | bytearray, tail: int, count: int
) -> argparse.Namespace:
    """Bind every command before installation, from the intact original bank layout."""
    slots: list[int] = []
    for bank in range(0x140000, 0x200000, 0x20000):
        if bank == tail & ~0x1FFFF:
            continue
        at = free_tail(flash, bank)
        while at + 4124 < bank + 0x20000 and len(slots) < count:
            slots.append(at)
            at += 4124
    require(len(slots) == count, "Not enough independently reserved batch journals")
    binding = b"HPCBTCH1" + struct.pack("<2I", tail, count)
    binding += struct.pack("<32I", *slots, *([0] * (32 - count)))
    binding += struct.pack("<I", zlib.crc32(binding))
    package = root / "batch-package"
    package.mkdir()
    images, symbols = {}, {}
    for suffix in ("", "-replay", "-append"):
        image = "installation-reclaim-batch" + suffix
        symbols[suffix] = symbol_offsets(args.build / (image + ".elf"), args.nm)
        initialized = bytearray((args.build / (image + ".bin")).read_bytes())
        at = symbols[suffix]["reclaim_binding"]
        require(
            initialized[at : at + len(binding)] == b"HPCBTCH1" + bytes(len(binding) - 8),
            "Missing owned batch binding in initialized ELF data",
        )
        initialized[at : at + len(binding)] = binding
        images[suffix] = initialized
    library = batch_library(args.model, images, symbols, binding)
    (package / "expected-library.hp").write_bytes(library)
    # Staging and explicit replay invoke the same installed programs that
    # own the bindings. No command body is transferred for these calls.
    pack = packager()
    word = pack.immediate
    for name, index in (("batch", 6), ("replay", 0)):
        call = (
            word(0x2D9D) + word(0x2E92) + word(LIBRARY_ID, 3) + word(index, 3) + word(0x312B) + "0"
        )
        (package / f"invoke-{name}.hp").write_bytes(
            b"HPHP49-C" + bytes(int(call[i : i + 2][::-1], 16) for i in range(0, len(call), 2))
        )
    for suffix, initialized in images.items():
        image = "installation-reclaim-batch" + suffix
        (package / (image + ".bin")).write_bytes(initialized)
        (package / (image + ".hp")).write_bytes(
            pack.package(
                bytes(initialized),
                symbols[suffix]["__image_end"],
                model=args.model,
                fresh_copy=suffix != "-append",
            )
        )
        shutil.copyfile(args.build / (image + ".elf"), package / (image + ".elf"))
    return argparse.Namespace(
        **(vars(args) | {"build": package, "batch_slot": tail, "journals": slots})
    )


def verify_batch_append_restart(
    args: argparse.Namespace,
    append: Path,
    root: Path,
    transfer: Callable[..., None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
) -> Path:
    reopened = root / "batch-append-restart"
    reopened.mkdir()
    shutil.copytree(append / "state", reopened / "state")
    with emulator(
        args, reopened, "22000 capture home\n24000 finish-install\n", ["--reset"], flash_busy=True
    ) as child:
        completed(child, 90)
    require_stock_pc(reopened / "state")
    require(verify_busy_reads(args, reopened) == 0, "Restart programmed the completed append")
    verify_user_startup(reopened / "state", 4)
    require(
        (reopened / "state/flash").read_bytes() == (append / "state/flash").read_bytes(),
        "Configuration rewrote the replacement allocation",
    )
    # The freshly copied configuration code can be garbage-collected on
    # return. Exercise the same installed command again and inspect this
    # invocation's owned CODE, stack guards, mapping and diagnostic.
    checked = root / "batch-append-recheck"
    transfer(
        args,
        checked,
        reopened / "state",
        args.build,
        "RCAUDIT",
        package_name="invoke-replay.hp",
        remote_commands=["-95 CF HOME CLEAR 'RCAUDIT' RCL"],
    )
    verify_probe(
        reopened / "state",
        checked / "state",
        args.build,
        args.nm,
        0,
        args.journals[0],
        image="installation-reclaim-batch-replay",
        fresh_copy=True,
    )
    require(verify_busy_reads(args, checked) == 0, "Closed batch programmed Flash")
    return reopened


def supply_batch_request(source: Path, record: bytes) -> bytearray:
    from template import retry_record, word

    # Supply the caller's bytes in a Port 1 backup containing a native string.
    # The Stock USB server can then launch the small writer without duplicating
    # a nearly bank-sized request in its main RAM.
    payload = word(0x2A2C) + word(5 + 2 * len(record)) + nibbles(record)
    fields = word(2, 2) + nibbles(b"RQ") + word(2, 2)
    size = 5 + len(fields) + len(payload) + 5 + 1 + 4
    content = word(size) + fields + payload + word(0x2911) + "0"
    backup = retry_record(0x2B62, content, 4 + (5 + size) // 2)[4:]
    ram = bytearray((source / "sram").read_bytes())
    require(ram[0x20000:0x40000] == bytes(0x20000), "Request fixture needs empty Port 1")
    require(backup[14 : 14 + len(record)] == record, "Request is misaligned")
    ram[0x20000 : 0x20000 + len(backup)] = backup
    (source / "sram").write_bytes(ram)

    return ram[0x20000:0x40000]


def verify_batch_append(
    args: argparse.Namespace,
    before: Path,
    root: Path,
    transfer: Callable[..., None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
) -> None:
    from recovery_verify import home_object
    from template import retry_library

    record = retry_library(123, BATCH_APPEND_BYTES)
    source = root / "batch-append-source"
    shutil.copytree(before, source)
    request_bank = supply_batch_request(source, record)
    image = "installation-reclaim-batch-append"
    append = root / "batch-append"
    transfer(args, append, source, args.build, "RCAPP", package_name=image + ".hp")
    expected = bytearray((before / "flash").read_bytes())
    slot = args.batch_slot
    expected[slot : slot + len(record)] = record
    verify_probe(
        source, append / "state", args.build, args.nm, 0, slot, image=image, expected_flash=expected
    )
    require(verify_busy_reads(args, append) > 0, "Recovered slot was never programmed")
    require(
        (append / "state/sram").read_bytes()[0x20000:0x40000] == request_bank,
        "Append changed the request in Port 1",
    )

    reopened = verify_batch_append_restart(
        args, append, root, transfer, verify_busy_reads, emulator, completed
    )
    recall = root / "batch-append-recall"
    transfer(
        args,
        recall,
        reopened / "state",
        args.build,
        "RCAPP",
        installed=True,
        execute=False,
        remote_commands=["HOME :2:123 RCL 'BIGREAD' STO"],
        execution_ms=5000,
    )
    require_stock_pc(recall / "state")
    require((recall / "state/flash").read_bytes() == expected, "Restart or recall changed Flash")
    read = reader(recall / "state")
    address = home_object(read, b"BIGREAD")
    obj = nibbles(record[4:])
    span = 5 + int(obj[5:10][::-1], 16)
    require(
        all(read(address + i, 1) == int(obj[i], 16) for i in range(span)),
        "Stock recalled different library contents",
    )


def verify_batch_rejections(
    args: argparse.Namespace,
    source: Path,
    root: Path,
    library_slot: int,
    transfer: Callable[..., None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
) -> None:
    from template import retry_library

    for label, result in (("duplicate", -6), ("changed-library", -4)):
        conflict = root / f"batch-{label}-source"
        shutil.copytree(source, conflict)
        flash = bytearray((conflict / "flash").read_bytes())
        if label == "duplicate":
            existing = retry_library(123, 28)
            donor = free_tail(flash, args.journals[0] & ~0x1FFFF)
            flash[donor : donor + len(existing)] = existing
        else:
            # The same registered ID and a valid native CRC are insufficient.
            # Keep both commands intact but break the sealed content identity.
            altered = changed_library_title((args.build / "expected-library.hp").read_bytes())
            body = altered[8:]
            flash[library_slot + 4 : library_slot + 4 + len(body)] = body
        (conflict / "flash").write_bytes(flash)
        if label == "changed-library":
            installed_recovery(flash, altered, LIBRARY_ID, None, read=reader(conflict))
        rejected = root / f"batch-{label}"
        transfer(args, rejected, conflict, args.build, "RCBATCH", package_name="invoke-batch.hp")
        verify_probe(
            conflict,
            rejected / "state",
            args.build,
            args.nm,
            result,
            0xFFFFFFFF,
            image="installation-reclaim-batch",
            fresh_copy=True,
        )
        require(verify_busy_reads(args, rejected) == 0, f"{label} programmed Flash")


def verify_batch_staging(
    args: argparse.Namespace,
    clean: Path,
    root: Path,
    transfer: Callable[..., None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
) -> tuple[int, int]:
    from template import retry_backup, retry_library

    flash: bytes | bytearray = (clean / "flash").read_bytes()
    target = next(
        bank
        for bank in range(0x140000, 0x200000, 0x20000)
        if free_tail(flash, bank) == bank + 0x105
    )
    tail = free_tail(flash, target)
    original = flash[target : target + 3 * 4096]
    args = bind_batch(args, root, flash, tail, 3)
    baseline = root / "batch-installation"
    baseline.mkdir()
    reserve_bank_tail(clean, baseline / "reserved", target)
    before, slot, _ = installed_baseline(
        args,
        baseline / "reserved",
        baseline,
        transfer=transfer,
        emulator=emulator,
        completed=completed,
        target=target,
        user_startup=True,
    )
    verify_user_startup(before, 1)
    require(slot >> 17 != target >> 17, "Stock placed the recovery root in the target bank")
    require(
        (before / "flash").read_bytes() == (baseline / "installed/state/flash").read_bytes(),
        "First configuration wrote Flash without a committed request",
    )
    source = root / "batch-suffix"
    shutil.copytree(before, source)
    supply_batch_request(source, retry_library(123, BATCH_APPEND_BYTES))
    flash = bytearray((source / "flash").read_bytes())
    # Shorten the fixture reservation to the three-sector deleted suffix.
    size = 2 * 4096 + 40
    flash[tail : tail + size] = b"\0" + (2 * size - 2).to_bytes(3, "little") + b"R" * (size - 4)
    # Keep the request from fitting directly in another empty bank. A live
    # backup also prevents that bank from competing as a reclaimable suffix.
    for bank in range(0x140000, 0x200000, 0x20000):
        end = free_tail(flash, bank)
        if bank != target and bank + 0x20000 - end >= BATCH_APPEND_BYTES:
            backup = retry_backup(64, f"B{bank // 0x20000:X}".encode("ascii"))
            flash[end : end + len(backup)] = backup
    (source / "flash").write_bytes(flash)
    first, second, last = args.journals
    dest = root / "batch-staged"
    image = "installation-reclaim-batch"
    verify_batch_rejections(args, source, root, slot, transfer, verify_busy_reads)
    transfer(args, dest, source, args.build, "RCBATCH", package_name="invoke-batch.hp")
    for i, slot in enumerate(args.journals):
        address = target + 4096 * i
        record = bytearray.fromhex("7e362030") + b"HPCSECT1"
        record += struct.pack("<3I", slot, address, 4096) + original[4096 * i : 4096 * (i + 1)]
        record += struct.pack("<I", zlib.crc32(record[1:]))
        flash[slot : slot + len(record)] = record
    base = verify_probe(
        source,
        dest / "state",
        args.build,
        args.nm,
        0,
        first,
        image=image,
        expected_flash=flash,
        fresh_copy=True,
    )
    symbols = symbol_offsets(args.build / (image + ".elf"), args.nm)
    ram = (dest / "state/sram").read_bytes()
    operations = struct.unpack_from("<I", ram, base + symbols["storage_result"] + 4)[0]
    require(operations > 0, "Empty batch publication")
    if args.flash_busy_reads:
        require(verify_busy_reads(args, dest) == operations, "Batch staging busy count")
    if args.flash_busy_reads >= 2:
        # The body is programmed by aligned halfwords, followed by the status.
        first_writes = 1 + len(
            {(first + i) & ~1 for i in range(1, 4124) if flash[first + i] != 0xFF}
        )
        cut = root / "batch-stage-cut"
        transfer(
            args,
            cut,
            source,
            args.build,
            "RCBATCH",
            (first_writes + 2, args.flash_busy_reads // 2, 0x5555),
            package_name="invoke-batch.hp",
        )
        torn: bytes | bytearray = (cut / "state/flash").read_bytes()
        initial = (source / "flash").read_bytes()
        require(torn[:second] == flash[:second], "First journal did not finish before cutoff")
        require(
            torn[second] == 0xFF
            and torn[second : second + 4124] != initial[second : second + 4124],
            "Second journal was not interrupted during body publication",
        )
        require(torn[second + 4124 :] == initial[second + 4124 :], "Cut modified unstarted storage")
        restart = root / "batch-stage-restart"
        shutil.copytree(before, restart)
        shutil.copyfile(cut / "state/flash", restart / "flash")
    replay = root / "batch-replayed"
    image += "-replay"
    published = root / "batch-published"
    shutil.copytree(before, published)
    shutil.copyfile(dest / "state/flash", published / "flash")
    transfer(args, replay, published, args.build, "RCREPLAY", package_name="invoke-replay.hp")
    flash[target : target + len(original)] = original
    for i in range(3):
        flash[args.journals[i]] = 0
    base = verify_probe(
        source,
        replay / "state",
        args.build,
        args.nm,
        0,
        first,
        image=image,
        fresh_copy=True,
        expected_flash=flash,
    )
    if args.flash_busy_reads >= 2:
        resumed = root / "batch-stage-completed"
        transfer(args, resumed, restart, args.build, "RCREPLAY", package_name="invoke-replay.hp")
        verify_probe(
            source,
            resumed / "state",
            args.build,
            args.nm,
            0,
            first,
            image=image,
            fresh_copy=True,
            expected_flash=flash,
        )
    ram = (replay / "state/sram").read_bytes()
    symbols = symbol_offsets(args.build / (image + ".elf"), args.nm)
    total = struct.unpack_from("<I", ram, base + symbols["storage_result"] + 4)[0]
    # Each changed sector needs one erase and one program per non-erased halfword.
    per_sector = [
        1 + sum(word != 0xFFFF for (word,) in struct.iter_unpack("<H", original[i : i + 4096]))
        for i in range(0, len(original), 4096)
    ]
    require(total == sum(per_sector) + 3, "Unexpected replay or journal retirement count")
    if args.flash_busy_reads:
        require(verify_busy_reads(args, replay) == total, "Batch replay busy count")
    if args.flash_busy_reads >= 2:
        # Interrupt the second erase. The highest sector is already restored and
        # all journals must survive intact for the new invocation.
        cut = root / "batch-cut"
        mask = 0x5555
        # The original installed configuration must find the journals with
        # the staging invocation and its entire RAM image gone.
        cut.mkdir()
        shutil.copytree(published, cut / "state")
        sequence = "22000 capture home\n24000 finish-install\n"
        with emulator(
            args,
            cut,
            sequence,
            ["--reset"],
            flash_busy=True,
            power_cut=(per_sector[-1] + 1, args.flash_busy_reads // 2, mask),
        ) as child:
            require(child.wait(timeout=90) == 86, "Warmstart missed the requested erase cutoff")
        torn = bytearray((published / "flash").read_bytes())
        torn[target + 8192 : target + 12288] = original[8192:]
        for i in range(target + 4096, target + 8192):
            torn[i] |= mask >> (8 * (i % 2)) & 255
        require((cut / "state/flash").read_bytes() == torn, "Unexpected torn second sector")
        previous = cut
        for boots, (name, writes) in enumerate(
            (("batch-resumed", total - per_sector[-1]), ("batch-rechecked", 0)), 2
        ):
            phase = root / name
            phase.mkdir()
            shutil.copytree(previous / "state", phase / "state")
            with emulator(args, phase, sequence, ["--reset"], flash_busy=True) as child:
                completed(child, 90)
            verify_restart(before, replay / "state", phase / "state")
            require(verify_busy_reads(args, phase) == writes, "Unexpected warmstart write count")
            verify_user_startup(phase / "state", boots)
            previous = phase

        lost = root / "batch-ram-loss"
        shutil.copytree(cut / "state", lost / "state")
        clear_ram_images(lost / "state")
        cold = "20000 tap f6\n40000 tap f6\n60000 capture home\n62000 finish-install\n"
        with emulator(args, lost, cold, ["--reset"], flash_busy=True) as child:
            completed(child, 90)
        verify_restart(before, replay / "state", lost / "state")
        require(
            verify_busy_reads(args, lost) == total - per_sector[-1],
            "RAM-loss restart did not resume the pending sectors",
        )
        verify_batch_append(
            args, previous / "state", root, transfer, verify_busy_reads, emulator, completed
        )
        # Cut the second journal close after the first status is already zero.
        close_cut = root / "batch-close-cut"
        transfer(
            args,
            close_cut,
            published,
            args.build,
            "RCREPLAY",
            (total - 1, args.flash_busy_reads // 2, 2 << (8 * (second & 1))),
            package_name="invoke-replay.hp",
        )
        closing = bytearray(flash)
        closing[second] = 0x7C
        closing[last] = 0x7E
        require(
            (close_cut / "state/flash").read_bytes() == closing, "Unexpected torn journal close"
        )
        close_restart = root / "batch-close-restart"
        shutil.copytree(before, close_restart)
        shutil.copyfile(close_cut / "state/flash", close_restart / "flash")
        finished = root / "batch-close-finished"
        transfer(
            args, finished, close_restart, args.build, "RCREPLAY", package_name="invoke-replay.hp"
        )
        verify_probe(
            before,
            finished / "state",
            args.build,
            args.nm,
            0,
            first,
            image=image,
            fresh_copy=True,
            expected_flash=flash,
        )
        require(
            verify_busy_reads(args, finished) == 2, "Restart must only finish two journal closes"
        )
    return operations, total - 3


def verify_reclaim_plan(
    args: argparse.Namespace, before: Path, root: Path, slot: int, transfer: Callable[..., None]
) -> int:
    # Model a logically removed 40-byte allocation in the first sector of bank 12.
    target = 0x1C0000
    source = root / "deleted-suffix"
    shutil.copytree(before, source)
    flash = bytearray((source / "flash").read_bytes())
    sector = bytes(flash[target : target + 4096])
    require(sector[0x100:0x102] == b"\xf0\x0c", "Unexpected target bank identity")
    require(sector[0x105:] == b"\xff" * (4096 - 0x105), "Target sector already occupied")
    flash[target + 0x105 : target + 0x105 + 40] = bytes.fromhex("004e0000") + b"R" * 36
    (source / "flash").write_bytes(flash)
    dest = root / "reclaim"
    transfer(args, dest, source, args.build, "RCPLAN", package_name="installation-reclaim.hp")
    require(free_tail(flash, JOURNAL_SLOT & ~0x1FFFF) == JOURNAL_SLOT, "Journal slot occupied")
    capsule = bytearray.fromhex("7e362030") + b"HPCSECT1"
    capsule += struct.pack("<3I", JOURNAL_SLOT, target, len(sector)) + sector
    capsule += struct.pack("<I", zlib.crc32(capsule[1:]))
    authority = armed_authority(JOURNAL_SLOT, target, capsule)
    authority[0] = 0x7F
    flash[JOURNAL_SLOT:AUTHORITY_SLOT] = capsule
    flash[AUTHORITY_SLOT : AUTHORITY_SLOT + len(authority)] = authority
    base = verify_probe(
        source,
        dest / "state",
        args.build,
        args.nm,
        0,
        slot,
        image="installation-reclaim",
        expected_flash=flash,
    )
    symbols = symbol_offsets(args.build / "installation-reclaim.elf", args.nm)
    ram = (dest / "state/sram").read_bytes()
    require(
        struct.unpack_from("<3I", ram, base + symbols["transaction_pair"])
        == (JOURNAL_SLOT, AUTHORITY_SLOT, target),
        "Unexpected reclaim plan coordinates",
    )
    start = base + symbols["transaction_scratch"]
    require(ram[start : start + len(capsule)] == capsule, "Reclaim readback differs from plan")

    # The two records are durable. Model only the remaining authorization step.
    armed = root / "reclaim-armed"
    shutil.copytree(dest / "state", armed)
    flash[AUTHORITY_SLOT] = 0x7E
    (armed / "flash").write_bytes(flash)

    recovered = root / "reclaim-replayed"
    transfer(args, recovered, armed, args.build, "RCREPLAY")
    after = (recovered / "state/flash").read_bytes()
    verify_flash(flash, after, JOURNAL_SLOT, target, retire=True, authority_slot=AUTHORITY_SLOT)
    require(free_tail(after, target) == target + 0x105, "Deleted slot did not become free")
    require_stock_pc(recovered / "state")
    return int(struct.unpack_from("<I", ram, base + symbols["storage_result"] + 4)[0])


def run_installation(
    args: argparse.Namespace,
    clean: Path,
    *,
    transfer: Callable[..., None],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
) -> None:
    from abort import run_abort
    from creation import run_creation_abort, run_creation_publication, run_creation_visibility
    from staging import run_staging
    from startup import run_port1_inventory, verify_startup

    root = args.output / "installation"
    root.mkdir()
    build = args.build

    missing = root / "missing"
    transfer(args, missing, clean, build, "INSTEST", package_name="installation.hp")
    base = verify_probe(clean, missing / "state", build, args.nm, -8, 0xFFFFFFFF)
    startup_missing = verify_startup(clean, missing / "state", build, args.nm, base)
    verify_placement(clean, missing / "state", build, args.nm, base, existing=False)
    verify_preparation(clean, missing / "state", build, args.nm, base, existing=False)
    require(verify_busy_reads(args, missing) == 0, "Missing-library lookup wrote Flash")
    print("Native installation lookup rejected the absent library", flush=True)
    before, slot, size = installed_baseline(
        args, clean, root, transfer=transfer, emulator=emulator, completed=completed
    )
    staged = verify_reclaim_plan(args, before, root, slot, transfer)
    require(staged > 0, "Empty reclaim publication")
    if args.flash_busy_reads:
        require(verify_busy_reads(args, root / "reclaim") == staged, "Reclaim staging busy count")
    reclaim_operations = verify_busy_reads(args, root / "reclaim-replayed")
    if args.flash_busy_reads:
        require(reclaim_operations > 0, "Reclaim replay performed no Flash operations")
    matched = root / "matched"
    transfer(args, matched, before, build, "INSTEST", package_name="installation.hp")
    base = verify_probe(before, matched / "state", build, args.nm, 0, slot)
    startup_matched = verify_startup(before, matched / "state", build, args.nm, base)
    verify_placement(before, matched / "state", build, args.nm, base, existing=True)
    verify_preparation(before, matched / "state", build, args.nm, base, existing=True)
    require(verify_busy_reads(args, matched) == 0, "Installed-library lookup wrote Flash")
    startup_port1 = run_port1_inventory(
        args, clean, root, transfer=transfer, verify_busy_reads=verify_busy_reads
    )
    run_staging(
        args,
        before,
        root,
        slot,
        transfer=transfer,
        emulator=emulator,
        completed=completed,
        verify_busy_reads=verify_busy_reads,
    )
    transactions = []
    run_abort(args, before, root, slot, transfer=transfer, verify_busy_reads=verify_busy_reads)
    run_creation_visibility(
        args,
        before,
        root,
        slot,
        emulator=emulator,
        completed=completed,
        verify_busy_reads=verify_busy_reads,
    )
    for label, status in (
        ("armed", 1),
        ("damaged", 1),
        ("retiring", 2),
        ("closed", 0),
        ("unpublished", -4),
    ):
        source = root / (label + "-input")
        prepare(before, source, JOURNAL_SLOT, TARGET, bound=True)
        flash = bytearray((source / "flash").read_bytes())
        if label != "damaged":
            flash[TARGET : TARGET + 4096] = (before / "flash").read_bytes()[TARGET : TARGET + 4096]
        if label == "retiring":
            flash[JOURNAL_SLOT] = 0x7C
        elif label == "closed":
            flash[JOURNAL_SLOT] = flash[AUTHORITY_SLOT] = 0
        elif label == "unpublished":
            flash[AUTHORITY_SLOT] = 0xFF
        (source / "flash").write_bytes(flash)
        phase = root / label
        transfer(
            args,
            phase,
            source,
            build,
            "INSTEST",
            package_name="installation-transaction.hp",
            consume=True,
        )
        verify_probe(
            source,
            phase / "state",
            build,
            args.nm,
            status,
            slot if status >= 0 else 0xFFFFFFFF,
            image="installation-transaction",
        )
        require(
            verify_busy_reads(args, phase) == 0,
            "Installed transaction preflight wrote Flash",
        )
        transactions.append(label)
        print(f"Installed transaction preflight verified: {label}", flush=True)
    from store import run_storage

    run_storage(
        args,
        clean,
        root,
        transfer=transfer,
        emulator=emulator,
        completed=completed,
        verify_busy_reads=verify_busy_reads,
    )
    run_creation_publication(
        args, before, root, slot, transfer=transfer, verify_busy_reads=verify_busy_reads
    )
    run_creation_abort(
        args,
        before,
        root,
        slot,
        transfer=transfer,
        emulator=emulator,
        completed=completed,
        verify_busy_reads=verify_busy_reads,
    )
    (args.output / "result.json").write_text(
        json.dumps(
            {
                "status": "pass",
                "model": args.model,
                "suite": "installation",
                "slot": slot,
                "bytes": size,
                "transactions": transactions,
                "reclaim_replay": True,
                "reclaim_flash_operations": reclaim_operations,
                "startup_inventory": {
                    "missing": startup_missing,
                    "matched": startup_matched,
                    "port1": startup_port1,
                },
                "creation_publication": True,
                "selected_storage": True,
                "unarmed_staging": True,
                "reservation_abort": True,
                "creation_claim_visibility": True,
            },
            indent=2,
        )
        + "\n"
    )
    print(
        "PASS: native installation, transaction preflight and creation lifecycle",
        flush=True,
    )


def run_publication_suite(
    args: argparse.Namespace,
    clean: Path,
    *,
    transfer: Callable[..., None],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
) -> None:
    from publication import run_publication

    root = args.output / "installation"
    root.mkdir()
    before, slot, size = installed_baseline(
        args, clean, root, transfer=transfer, emulator=emulator, completed=completed
    )
    batch_writes, batch_replay = verify_batch_staging(
        args, clean, root, transfer, verify_busy_reads, emulator, completed
    )
    run_publication(
        args,
        before,
        slot,
        transfer=transfer,
        emulator=emulator,
        completed=completed,
        verify_busy_reads=verify_busy_reads,
    )
    (args.output / "result.json").write_text(
        json.dumps(
            {
                "status": "pass",
                "model": args.model,
                "suite": "publication",
                "batch_append_request_bytes": BATCH_APPEND_BYTES,
                "batch_installed_command": True,
                "batch_changed_library_rejected": True,
                "batch_staging_flash_operations": batch_writes,
                "batch_replay_flash_operations": batch_replay,
                "batch_retirement_flash_operations": 3,
                "batch_staging_restart": args.flash_busy_reads >= 2,
                "batch_middle_erase_restart": args.flash_busy_reads >= 2,
                "batch_append_stock_recall": args.flash_busy_reads >= 2,
                "batch_automatic_warmstart": args.flash_busy_reads >= 2,
                "batch_library_configuration": args.flash_busy_reads >= 2,
                "batch_user_startup_preserved": args.flash_busy_reads >= 2,
                "batch_ram_loss": args.flash_busy_reads >= 2,
                "batch_retirement_restart": args.flash_busy_reads >= 2,
                "slot": slot,
                "bytes": size,
                "reservation_creation": [
                    "existing-different",
                    "existing-identical",
                    "lost-write-ack",
                ],
                "publication": True,
                "cancellation": True,
            },
            indent=2,
        )
        + "\n"
    )
    print("PASS: native transaction publication, rejection and cancellation", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Generate the native installation fixture")
    parser.add_argument("output", type=Path)
    generate_fixture(parser.parse_args().output)
