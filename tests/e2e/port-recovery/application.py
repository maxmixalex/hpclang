"""Exercise an installed SDK application through the public Port 2 API."""

from __future__ import annotations

import argparse
import errno
import json
import shutil
import struct
import subprocess
import zlib
from collections.abc import Callable
from concurrent.futures import ThreadPoolExecutor
from contextlib import AbstractContextManager
from pathlib import Path
from typing import cast

import notebook_ui
from installation import installed_baseline, verify_user_startup
from prepare import clear_ram_images, free_tail
from recovery_verify import (
    home_string,
    require,
    require_stock_pc,
    verify_rebuilt_catalog,
    verify_zero_real_array,
)
from reservation import packager, reader

BANK = 0x20000
SECTOR = 4096
FIRST = 0x140000
TARGET = FIRST + BANK
POOL = 0x1C0105
LOG = 0x1C1000
IMAGE = LOG + SECTOR
PUBLISHED = 0x7F

# Native library X (1023) with a message, CRC and allocation header. Stock
# must rediscover it even if power fails while erasing the bank identity.
LIVE = bytes.fromhex(
    "537e0010402b200700015801ff0300000f000000000000809e024700c0a20201"
    "001000003300800637c616e67606c296262617269707d2563637177656b6eafd"
)
PREFIX = 0x105 + len(LIVE)
SLOT = TARGET + PREFIX


def fill_tails(before: Path, full: Path) -> bytes:
    """Leave no direct placement. Dirty three sectors in the first eligible bank."""
    shutil.copytree(before, full)
    flash = bytearray((full / "flash").read_bytes())
    for bank in range(FIRST, len(flash), BANK):
        at = free_tail(flash, bank)
        if bank == TARGET:
            require(at == bank + 0x105, "Expected an empty target bank")
            flash[at:SLOT] = LIVE
            at = SLOT
        size = (bank + BANK - at - 1) & ~3
        if size:
            flash[at : at + 4] = b"\0" + (2 * size - 2).to_bytes(3, "little")
        if bank == TARGET:
            flash[at + 4 : bank + 3 * SECTOR] = bytes(bank + 3 * SECTOR - at - 4)
    (full / "flash").write_bytes(flash)
    return bytes(flash)


def check_early_configuration(
    args: argparse.Namespace,
    prepared: Path,
    operation: str,
    *,
    transfer: Callable[..., None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
    enrolling: bool = False,
) -> None:
    """Stock registers a Port 0 library whose CONFIG runs before 1701."""
    pack = packager()
    library = pack._configuration_library(pack.immediate(0x2D9D) + pack.immediate(0x312B), 1024)
    root: Path = args.output
    (root / "early.hp").write_bytes(library)
    phase = root / f"early-{operation}"
    transfer(
        args,
        phase,
        prepared,
        root,
        "EARLY",
        package_name="early.hp",
        remote_commands=[
            "-95 CF HOME CLEAR 'EARLY' RCL 0 STO 'EARLY' PURGE",
            "HOME 'AUTONOTE' RCL CKCOPY",
        ],
        execution_ms=19500,
    )
    state = phase / "state"
    require_stock_pc(state)
    require_return(state, (100 if enrolling else 400) + errno.EBUSY)
    read = reader(state)
    port = read(0x80716)
    size = 5 + read(port + 5)
    require(
        size == 73 and read(port) == 0x2B40 and read(port + 36, 3) == 1024,
        "Missing earlier Port 0 library",
    )
    require(
        [
            read(0x86123 + 16 * i)
            for i in range(read(0x8611D, 3))
            if read(0x86120 + 16 * i, 3) == 1024
        ]
        == [port + 36],
        "Stock did not register the earlier Port 0 library",
    )
    require(
        (state / "flash").read_bytes() == (prepared / "flash").read_bytes()
        and verify_busy_reads(args, phase) == 0,
        f"Earlier CONFIG did not prevent {operation}",
    )
    print(f"Earlier Port 0 CONFIG blocked {operation}", flush=True)


def pin_target(full: Path, destination: Path) -> bytearray:
    """Retain an encoded DOACPTR into the selected bank in another deleted object."""
    shutil.copytree(full, destination)
    selector = reader(destination)(0x26BBB + 7 * (TARGET // BANK - 2))
    data = bytearray((destination / "flash").read_bytes())
    at = TARGET + BANK + 0x110
    require(data[at : at + 8] == b"\xff" * 8, "Unexpected retained data")
    pointer = 0x40000 + 2 * PREFIX + 24
    data[at : at + 8] = ((selector << 40) | (pointer << 20) | 0x2BAA).to_bytes(8, "little")
    (destination / "flash").write_bytes(data)
    return data


def require_return(state: Path, expected: int) -> None:
    """Use the independent launcher's self-addressed record to rule out a skipped launch."""
    ram = (state / "sram").read_bytes()
    results = []
    for at in range(0, len(ram) - 167, 4):
        if ram[at + 164 : at + 168] == b"XEBN":
            record = struct.unpack_from("<42I", ram, at)
            if record[4] == 0x08000000 + at:
                results.append(record[40])
    require(results == [expected], f"Expected application status {expected}, got {results}")


def full_log(full: Path, destination: Path, completed: bytes | bytearray) -> None:
    """Fast-forward the closed history using a real retired descriptor."""
    shutil.copytree(full, destination)
    flash = bytearray((destination / "flash").read_bytes())
    entry = bytearray(completed[LOG : LOG + 64])
    require(entry[0] == 0 and entry[1:8] == b"HPCOP01", "Expected a closed log cell")
    for at in range(LOG, IMAGE, len(entry)):
        struct.pack_into("<I", entry, 8, at)
        struct.pack_into("<I", entry, 60, zlib.crc32(entry[1:60]))
        flash[at : at + len(entry)] = entry
    flash[IMAGE : IMAGE + SECTOR] = completed[IMAGE : IMAGE + SECTOR]
    (destination / "flash").write_bytes(flash)


def staged_copy(
    full: bytes | bytearray,
    completed: bytes | bytearray,
    *,
    slot: int = SLOT,
    log: int = LOG,
    prefix: bytes | bytearray | None = None,
) -> tuple[bytearray, int]:
    """Reconstruct the committed log and image before the first target erase."""
    sector = slot & -SECTOR
    end = (slot & -BANK) + BANK
    image = (full if prefix is None else prefix)[sector:slot] + b"\xff" * (sector + SECTOR - slot)
    require(completed[log + SECTOR : log + 2 * SECTOR] == image, "Unexpected retained bank prefix")
    cell = bytearray(completed[log : log + 64])
    require(cell[:8] == b"\0HPCOP01", "Log was not retired")
    require(struct.unpack_from("<I", cell, 8)[0] == log, "Wrong log slot")
    require(
        struct.unpack_from("<III", cell, 16) == (slot, (end - sector) // SECTOR, zlib.crc32(image)),
        "Wrong reclamation plan",
    )
    require(struct.unpack_from("<I", cell, 60)[0] == zlib.crc32(cell[1:60]), "Bad log CRC")
    cell[0] = PUBLISHED
    staged = bytearray(full)
    staged[log : log + 64] = cell
    staged[log + SECTOR : log + 2 * SECTOR] = image
    # One scratch erase, one program per retained word, then byte-wise log publication.
    operations = 1 + sum(w != 0xFFFF for (w,) in struct.iter_unpack("<H", image))
    operations += sum(b != 0xFF for b in cell)
    return staged, operations


def verify_replacement(
    full: bytes | bytearray, saved: bytes | bytearray, old: int, slot: int, log: int
) -> tuple[bytearray, int]:
    """Compare the entire chip, allowing the log, prefix, old status and new record."""
    bank = slot & -BANK
    staged, operations = staged_copy(full, saved, slot=slot, log=log)
    expected = bytearray(staged)
    expected[log] = expected[old] = 0
    end = free_tail(saved, bank)
    expected[slot:end] = saved[slot:end]
    expected[end : bank + BANK] = b"\xff" * (bank + BANK - end)
    require(saved[old] == 0 and saved[slot + 44] == 0x53, "Missing committed replacement")
    require(expected == saved, "Application touched unrelated allocations")
    return staged, operations


def check_editor(
    args: argparse.Namespace,
    root: Path,
    baseline: Path,
    log: int,
    *,
    resident: bool,
    transfer: Callable[..., None],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
) -> None:
    source = notebook_ui.install_editor(args, root, baseline, resident=resident, transfer=transfer)

    def save(state: Path, name: str, replace: bool) -> Path:
        saved = notebook_ui.save_in_editor(
            args, root / name, state, resident=resident, replace=replace, transfer=transfer
        )
        if resident:
            require_return(saved, 0)
        require(verify_busy_reads(args, saved.parent) > 0, "Notebook did not issue Flash commands")
        return saved

    old = free_tail((source / "flash").read_bytes(), FIRST)
    first = save(source, "first", False)
    created = (first / "flash").read_bytes()
    require(created[old] == 0x53, "Missing initial Notebook backup")
    slot = SLOT if resident else free_tail(created, FIRST)
    prepared = root / "full/state"
    full = fill_tails(first, prepared)
    reset_stock(args, prepared.parent, emulator=emulator, completed=completed)
    require(
        (prepared / "flash").read_bytes() == full and not verify_busy_reads(args, prepared.parent),
        "Preparing the full Notebook image changed Flash",
    )
    verify_user_startup(prepared, 2)
    second = save(prepared, "second", True)
    saved = (second / "flash").read_bytes()
    verify_replacement(full, saved, old, slot, log)
    after = root / "post/state"
    shutil.copytree(second, after)
    reset_stock(args, after.parent, emulator=emulator, completed=completed)
    verify_user_startup(after, 3)
    verify_rebuilt_catalog(prepared, after)
    require(
        (after / "flash").read_bytes() == saved and not verify_busy_reads(args, after.parent),
        "Completed Notebook backup required repair",
    )
    notebook_ui.read_after_restart(args, root / "read", after, transfer=transfer)
    require(not verify_busy_reads(args, root / "read"), "Stock recall programmed Flash")
    print(f"Notebook recovered space via {'Port 1' if resident else 'ARMToolbox'}", flush=True)


def reset_stock(
    args: argparse.Namespace,
    phase: Path,
    *,
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    cold: bool = False,
) -> None:
    state = phase / "state"
    sequence = "22000 capture home\n24000 finish-install\n"
    if cold:
        clear_ram_images(state)
        sequence = "20000 tap f6\n40000 tap f6\n60000 capture home\n62000 finish-install\n"
    with emulator(args, phase, sequence, ["--reset"], flash_busy=True) as child:
        completed(child, 120)
    require_stock_pc(state)


def fill_history(state: Path, output: Path, old: int, end: int) -> bytes:
    """Leave a live record at each bank end and only obsolete copies before HPCNOTE."""
    from template import retry_backup

    shutil.copytree(state, output)
    flash = bytearray((output / "flash").read_bytes())
    for bank in range(FIRST, len(flash), BANK):
        at = old if bank == FIRST else free_tail(flash, bank)
        latest = (
            flash[old:end] if bank == FIRST else retry_backup(36, f"END{bank // BANK}".encode())
        )
        size = ((bank + BANK - at - 1) & ~3) - len(latest)
        require(size >= 4, "No room for a deleted allocation")
        flash[at : at + 4] = b"\0" + (2 * size - 2).to_bytes(3, "little")
        at += size
        flash[at : at + len(latest)] = latest
        require(free_tail(flash, bank) == at + len(latest), "Missing final allocation")
    (output / "flash").write_bytes(flash)
    return bytes(flash)


def later_library() -> bytes:
    # Both Stock ROMs compile the same UserRPL CONFIG program for library 1702.
    # « CFGLOG "C" + 'CFGLOG' STO :2:HPCNOTE RCL 'CFGNOTE' STO »
    # Log before RCL so a failed read followed by a second boot is visible.
    program = (
        "d9d209b98384e2060346474c4f474c2a20700003485b93fe98384e2060346474c4f47441a8"
        "3937e3cfa20102384e2070840534e4f445541f6e3fe98384e2070346474e4f4455441a8393"
        "7e34d983b2130"
    )
    return cast(bytes, packager()._configuration_library(program, 1702))


def verify_consumer(state: Path, log: bytes, value: bytes) -> None:
    read = reader(state)
    require(home_string(read, b"CFGLOG") == log, "Missing or repeated CONFIG")
    require(home_string(read, b"CFGNOTE") == value, "CONFIG read a stale or torn backup")


def check_direct_replacement(
    args: argparse.Namespace,
    source: Path,
    old: int,
    *,
    transfer: Callable[..., None],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
) -> None:
    """Power loss between publishing the new value and deleting the old one."""
    root: Path = args.output
    check_early_configuration(
        args, source, "direct", transfer=transfer, verify_busy_reads=verify_busy_reads
    )
    original = (source / "flash").read_bytes()
    intent = free_tail(original, FIRST)
    (root / "later.hp").write_bytes(later_library())

    def save(phase: Path, cut: int | None = None) -> bytes:
        transfer(
            args,
            phase,
            source,
            root,
            "LATER",
            package_name="later.hp",
            remote_commands=[
                "-95 CF HOME CLEAR 'LATER' RCL 0 STO 'LATER' PURGE",
                "\"\" 'CFGLOG' STO \"wait\" 'CFGNOTE' STO",
                "HOME 'AUTONOTE' RCL CKCOPY",
            ],
            execution_ms=19500,
            power_cut=(cut, args.flash_busy_reads // 2, 0) if cut else None,
        )
        verify_consumer(phase / "state", b"", b"wait")
        return (phase / "state/flash").read_bytes()

    normal = root / "direct"
    saved = save(normal)
    require_stock_pc(normal / "state")
    require_return(normal / "state", 0)
    operations = verify_busy_reads(args, normal)
    end = free_tail(saved, FIRST)
    expected = bytearray(original)
    expected[old] = 0
    expected[intent:end] = saved[intent:end]
    require(
        operations > 1
        and saved == expected
        and saved[intent] == 0
        and saved[intent + 44] == 0x53
        and b"B" * 1024 in saved[intent:end],
        "Direct replacement changed unrelated Flash or reclaimed space",
    )

    # Leave both copies live. An earlier CONFIG would execute once before
    # repair and again when Stock rebuilds the catalog.
    cut = root / "direct-cut"
    expected[old] = 0x53
    expected[intent] = 0x7E
    require(save(cut, operations - 1) == expected, "Missed the direct replacement cut")
    boot = root / "direct-boot"
    state = boot / "state"
    shutil.copytree(cut / "state", state)
    reset_stock(args, boot, emulator=emulator, completed=completed)
    verify_rebuilt_catalog(normal / "state", state)
    verify_user_startup(state, 2)
    verify_consumer(state, b"C", b"B" * 1024)
    require(
        verify_busy_reads(args, boot) == 2 and (state / "flash").read_bytes() == saved,
        "Direct replacement did not close exactly the old copy and its intent",
    )
    print("Stock repaired a direct replacement before the next CONFIG", flush=True)


def check_history(
    args: argparse.Namespace,
    root: Path,
    state: Path,
    launch: Callable[..., bytes],
    old: int,
    end: int,
    log: int,
    replacement: bytes,
    *,
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
) -> None:
    prepared = root / "history/state"
    full = fill_history(state, prepared, old, end)
    reset_stock(args, prepared.parent, emulator=emulator, completed=completed)
    verify_user_startup(prepared, 2)
    verify_consumer(prepared, b"C", b"A" * 1024)
    require((prepared / "flash").read_bytes() == full, "History setup changed Flash")
    updated = launch("compact", prepared, recall=True)
    require(
        home_string(reader(root / "compact/state"), b"PRENOTE") == b"A" * 1024,
        "Stock could not read the last backup before compaction",
    )
    # Take the exact replacement from the ordinary successful append above.
    expected = bytearray(full)
    expected[old:end] = replacement
    expected[end:TARGET] = b"\xff" * (TARGET - end)
    staged, operations = staged_copy(full, updated, slot=end, log=log, prefix=expected)
    expected[log : log + 2 * SECTOR] = staged[log : log + 2 * SECTOR]
    expected[log] = 0
    require(updated == expected, "Compaction changed other records or misplaced the final backup")

    for name, committed in (("unpublished", False), ("published", True)):
        # The 0x5555 mask leaves the descriptor's publish bit set if power
        # fails on that command. The next command erases the old value.
        torn = launch(name, prepared, cut=operations + int(committed), consumer=True)
        damaged = bytearray(staged)
        if committed:
            damaged[TARGET - SECTOR : TARGET] = bytes(
                b | 0x55 for b in staged[TARGET - SECTOR : TARGET]
            )
        else:
            damaged[log] = 0xFF
        require(torn == damaged, f"Missed the {name} compaction cut")
        verify_consumer(root / name / "state", b"C", b"wait")
        restored = root / f"{name}-boot/state"
        shutil.copytree(root / name / "state", restored)
        reset_stock(args, restored.parent, emulator=emulator, completed=completed)
        verify_rebuilt_catalog(prepared, restored)
        verify_user_startup(restored, 3)
        expected_note = (b"B" if committed else b"A") * 1024
        verify_consumer(restored, b"CC", expected_note)
        require(
            home_string(reader(restored), b"BOOTNOTE") == expected_note
            and (restored / "flash").read_bytes() == (expected if committed else damaged)
            and bool(verify_busy_reads(args, restored.parent)) == committed,
            f"Wrong backup or unrelated writes after the {name} compaction cut",
        )
    print(
        "Stock CONFIG and STARTUP recalled the expected backup across compaction cuts", flush=True
    )


def check_ordinary_launcher(
    args: argparse.Namespace,
    clean: Path,
    *,
    transfer: Callable[..., None],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
) -> None:
    """ARMToolbox owns its ordinary first-bank slot before service installation."""
    from types import SimpleNamespace

    root: Path = args.output / "ordinary"
    root.mkdir()
    build = args.build
    require(
        (build / "ordinary-recovery.hp").read_bytes()
        == (build / "autosave-recovery.hp").read_bytes(),
        "Application-specific recovery image",
    )
    transfer(
        SimpleNamespace(**(vars(args) | {"flash_busy_reads": 0})),
        root / "toolbox",
        clean,
        build,
        "SETUP",
        package_name="SETUP.BIN",
        remote_commands=["-95 CF HOME CLEAR 2. 'SETUP' RCL"],
        actions="12000 chord on f3\n",
        execution_ms=23500,
    )
    installed = root / "toolbox/state"
    require_stock_pc(installed)
    source, slot, size = installed_baseline(
        args,
        installed,
        root,
        transfer=transfer,
        emulator=emulator,
        completed=completed,
        target=TARGET,
        user_startup=True,
        library_id=1701,
        package="ordinary-recovery.hp",
    )
    verify_user_startup(source, 1)
    before = (source / "flash").read_bytes()
    require(slot == 0x1E0105, "Unexpected Stock placement after ARMToolbox")

    def launch(
        name: str,
        source: Path,
        *,
        initial: bool = False,
        recall: bool = False,
        cut: int | None = None,
        consumer: bool = False,
    ) -> bytes:
        phase = root / name
        commands = []
        if consumer:
            # Do not let a failed recall pass by retaining the setup boot's value.
            commands.append("\"wait\" 'CFGNOTE' STO")
        if cut is not None:
            # The user program must read the torn sector on this very boot,
            # before any application or later host request can repair it.
            commands.append(
                r"""\{171} :2:HPCNOTE RCL 'BOOTNOTE' STO HPCBOOT "S" + 'HPCBOOT' STO \{187} 'STARTUP' STO"""
            )
        prefix = "-95 CF HOME CLEAR "
        if recall:
            prefix += ":2:HPCNOTE RCL 'PRENOTE' STO "
        transfer(
            args,
            phase,
            source,
            build,
            "AUTONOTE",
            installed=not initial,
            execute=False,
            package_name=f"ordinary-launchers/{args.model}.hp",
            remote_commands=[*commands, prefix + "'AUTONOTE' RCL"],
            actions="1500 chord rshift two\n3500 tap f1\n5500 capture toolbox\n6000 tap f1\n",
            execution_ms=32000,
            power_cut=(cut, args.flash_busy_reads // 2, 0x5555) if cut else None,
        )
        if cut is None:
            require_stock_pc(phase / "state")
        return (phase / "state/flash").read_bytes()

    phase = root / "save"
    saved = launch("save", source, initial=True)
    state = phase / "state"
    pool = slot + size
    require(
        saved[pool + 4 : pool + 13] == b"\x7fHPCPOOL1" and verify_busy_reads(args, phase) > 0,
        "Regular launcher failed to enroll",
    )
    expected = bytearray(before)
    for at in (free_tail(before, FIRST), pool):
        end = free_tail(saved, at & ~(BANK - 1))
        expected[at:end] = saved[at:end]
    require(saved == expected, "Regular launcher changed unrelated Flash")
    # The client only writes Flash after creating its Port 1 copy. A successful
    # deletion must therefore survive invalidation of the new-record shortcut.
    # Register a separate consumer in Port 0. Its CONFIG number sorts after
    # the recovery library in Port 2, despite Port 0 being scanned first.
    (root / "later.hp").write_bytes(later_library())
    transfer(
        args,
        root / "check",
        state,
        root,
        "AUTONOTE",
        installed=True,
        execute=False,
        extra_files=[("later.hp", "LATER")],
        remote_commands=[
            "-95 CF HOME CLEAR",
            """IFERR :1:HPCNOTE RCL THEN "none" END 'P1RESULT' STO""",
            ":2:HPCNOTE RCL 'P2RESULT' STO",
            "\"\" 'CFGLOG' STO \"wait\" 'CFGNOTE' STO",
            "'LATER' RCL 0 STO 'LATER' PURGE",
        ],
        execution_ms=5400,
    )
    checked = root / "check/state"
    require_stock_pc(checked)
    read = reader(checked)
    require(
        home_string(read, b"P1RESULT") == b"none" and home_string(read, b"P2RESULT") == b"A" * 1024,
        "RAM and Flash backups did not remain independent",
    )
    verify_consumer(checked, b"", b"wait")
    verify_user_startup(checked, 1)
    require(
        (checked / "flash").read_bytes() == saved and verify_busy_reads(args, root / "check") == 0,
        "Backup check changed Flash",
    )
    print("ARMToolbox launch saved Port 2 and removed its Port 1 copy", flush=True)

    # With ARMToolbox in the first bank, the sector that must survive a
    # partial erase holds part of the launcher as well as the old backup.
    prepared = root / "prepared/state"
    full = fill_tails(state, prepared)
    reset_stock(args, prepared.parent, emulator=emulator, completed=completed)
    verify_user_startup(prepared, 2)
    require(
        (prepared / "flash").read_bytes() == full and not verify_busy_reads(args, prepared.parent),
        "Preparing the shared sector changed Flash",
    )
    start = free_tail(saved, FIRST)
    sector = start & -SECTOR
    old = free_tail(before, FIRST)
    log = (pool + 80 + SECTOR - 1) & -SECTOR
    require(sector < old < start, "Old note did not share a sector with the launcher")
    updated = launch("replace", prepared)
    staged, operations = verify_replacement(full, updated, old, start, log)
    require(
        updated[old] == 0 and updated[start + 44] == 0x53 and b"B" * 1024 in updated[start:TARGET],
        "Ordinary launcher did not replace the old note",
    )
    check_history(
        args,
        root,
        checked,
        launch,
        old,
        start,
        log,
        updated[start + 44 : start + 44 + start - old],
        emulator=emulator,
        completed=completed,
        verify_busy_reads=verify_busy_reads,
    )
    # No other suffix sector contains data. Interrupt the first target erase.
    torn = launch("cut", prepared, cut=operations + 1)
    damaged = bytearray(staged)
    damaged[sector : sector + SECTOR] = bytes(b | 0x55 for b in staged[sector : sector + SECTOR])
    require(torn == damaged, "Missed the shared launcher sector cut")
    restored = root / "restored/state"
    shutil.copytree(root / "cut/state", restored)
    reset_stock(args, restored.parent, emulator=emulator, completed=completed)
    staged[start:TARGET] = b"\xff" * (TARGET - start)
    staged[log] = 0
    require(
        (restored / "flash").read_bytes() == staged
        and verify_busy_reads(args, restored.parent) > 0,
        "Unexpected data after launcher repair",
    )
    verify_rebuilt_catalog(prepared, restored)
    verify_user_startup(restored, 3)
    require(
        home_string(reader(restored), b"BOOTNOTE") == b"A" * 1024,
        "User STARTUP could not recall the old note on the recovery boot",
    )
    retried = launch("retry", restored, recall=True)
    require(
        retried == updated and home_string(reader(root / "retry/state"), b"PRENOTE") == b"A" * 1024,
        "Restored launcher did not recover and retry the old note",
    )
    transfer(
        args,
        root / "after",
        root / "retry/state",
        build,
        "AUTONOTE",
        installed=True,
        execute=False,
        remote_commands=["-95 CF HOME CLEAR :2:HPCNOTE RCL 'POSTNOTE' STO"],
        execution_ms=6200,
    )
    after = root / "after/state"
    require_stock_pc(after)
    verify_user_startup(after, 3)
    require(
        home_string(reader(after), b"POSTNOTE") == b"B" * 1024
        and (after / "flash").read_bytes() == updated
        and not verify_busy_reads(args, after.parent),
        "Stock could not read the replacement after relaunch",
    )
    print("Restored the shared ARMToolbox sector and relaunched to save again", flush=True)
    check_editor(
        args,
        root / "editor",
        source,
        log,
        resident=False,
        transfer=transfer,
        emulator=emulator,
        completed=completed,
        verify_busy_reads=verify_busy_reads,
    )


def check_resident_launcher(
    args: argparse.Namespace,
    clean: Path,
    *,
    transfer: Callable[..., None],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
) -> tuple[int, int]:
    root: Path = args.output
    before, slot, size = installed_baseline(
        args,
        clean,
        root,
        transfer=transfer,
        emulator=emulator,
        completed=completed,
        target=TARGET,
        user_startup=True,
        library_id=1701,
        package="autosave-recovery.hp",
    )
    verify_user_startup(before, 1)
    original = (before / "flash").read_bytes()
    require(
        original == (root / "installed/state/flash").read_bytes(), "Unenrolled boot changed Flash"
    )
    transfer(
        args,
        root / "loaded",
        before,
        args.build,
        "LEASRC",
        package_name="DATA.HP",
        extra_files=[("USER.HP", "AUTONOTE"), ("COPY.HP", "CKCOPY")],
        execute=False,
        remote_commands=["-95 CF HOME LEASRC :1:NBLSE STO", "'LEASRC' PURGE"],
    )

    def execute(
        source: Path,
        name: str,
        cut: int | None = None,
        *,
        status: int = 0,
        stop: bool = False,
    ) -> bytes:
        phase = root / name
        transfer(
            args,
            phase,
            source,
            args.build,
            "AUTONOTE",
            installed=True,
            remote_commands=(['-95 CF HOME CLEAR "stop" :0:HPCSTOP STO'] if stop else [])
            + ["HOME 'AUTONOTE' RCL CKCOPY"],
            execution_ms=19500,
            power_cut=(cut, args.flash_busy_reads // 2, 0x5555) if cut else None,
        )
        if not cut:
            require_stock_pc(phase / "state")
            require_return(phase / "state", status)
        return (phase / "state/flash").read_bytes()

    def restart(source: Path, name: str, expected: bytes | bytearray, *, cold: bool = False) -> int:
        phase = root / name
        state = phase / "state"
        shutil.copytree(source, state)
        reset_stock(args, phase, emulator=emulator, completed=completed, cold=cold)
        require((state / "flash").read_bytes() == expected, f"{name} changed unexpected data")
        verify_rebuilt_catalog(prepared, state)
        if not cold:
            verify_user_startup(state, 3)
        return verify_busy_reads(args, phase)

    def recall(source: Path, name: str, byte: bytes) -> None:
        phase = root / name
        transfer(
            args,
            phase,
            source,
            args.build,
            "AUTONOTE",
            installed=True,
            execute=False,
            remote_commands=["HOME :2:HPCNOTE RCL 'MYNOTE' STO"],
            execution_ms=5500,
        )
        state = phase / "state"
        require_stock_pc(state)
        require(
            home_string(reader(state), b"MYNOTE") == byte * 1024, "Stock recalled a different note"
        )
        require(
            (source / "flash").read_bytes() == (state / "flash").read_bytes(),
            "Recall changed Flash",
        )

    check_early_configuration(
        args,
        root / "loaded/state",
        "enrollment",
        transfer=transfer,
        verify_busy_reads=verify_busy_reads,
        enrolling=True,
    )
    created = execute(root / "loaded/state", "created")
    old = free_tail(original, FIRST)
    require(created[old] == 0x53 and b"A" * 1024 in created[old:TARGET], "First save failed")
    require(created[POOL + 4 : POOL + 13] == b"\x7fHPCPOOL1", "Missing fallback enrollment")
    require(
        created[LOG : IMAGE + SECTOR] == b"\xff" * (2 * SECTOR), "Direct create reclaimed space"
    )
    print("Public Port 2 create enrolled the installed recovery library", flush=True)
    check_direct_replacement(
        args,
        root / "created/state",
        old,
        transfer=transfer,
        emulator=emulator,
        completed=completed,
        verify_busy_reads=verify_busy_reads,
    )
    phase = root / "prepared"
    prepared = phase / "state"
    full = fill_tails(root / "created/state", prepared)
    reset_stock(args, phase, emulator=emulator, completed=completed)
    verify_user_startup(prepared, 2)
    require(
        (prepared / "flash").read_bytes() == full and verify_busy_reads(args, phase) == 0,
        "Clean boot wrote to Flash",
    )
    read = reader(prepared)
    require(
        [read(0x86120 + i * 16, 3) for i in range(read(0x8611D, 3))].count(1023) == 1,
        "Stock did not register library X",
    )
    pinned = pin_target(prepared, root / "pinned-source")
    require(
        execute(root / "pinned-source", "pinned", status=400 + errno.EBUSY) == pinned
        and verify_busy_reads(args, root / "pinned") == 0,
        "Reclaimed a referenced suffix",
    )
    check_early_configuration(
        args, prepared, "reclamation", transfer=transfer, verify_busy_reads=verify_busy_reads
    )
    saved = execute(prepared, "saved")
    require(b"B" * 1024 in saved[TARGET : TARGET + BANK], "Wrong new backup")
    staged, operations = verify_replacement(full, saved, old, SLOT, LOG)
    require(restart(root / "saved/state", "post-save", saved) == 0, "Closed service replayed")
    recall(root / "post-save/state", "new-note", b"B")
    print("Stock recalled the new value after automatic reclamation", flush=True)

    # The owner can disable a closed enrollment without erasing the
    # application, library, completed log or any other allocation.
    released = bytearray(saved)
    released[POOL + 4] = 0x3F
    require(
        execute(root / "saved/state", "released", stop=True) == released
        and verify_busy_reads(args, root / "released") == 1,
        "Retiring the enrollment changed more than one status bit",
    )
    require(
        restart(root / "released/state", "inactive", released) == 0,
        "Retired service ran at startup",
    )
    require(
        execute(root / "inactive/state", "again", status=700 + errno.ENOENT) == released
        and verify_busy_reads(args, root / "again") == 0,
        "Retired enrollment was reused",
    )
    print("Retired the closed enrollment and restarted without writes", flush=True)

    # Cut the second physical erase. The higher sector is blank, the lower
    # one still holds the native header, and the interrupted one is torn.
    torn = execute(prepared, "erase-cut", operations + 2)
    staged[TARGET + 2 * SECTOR : TARGET + 3 * SECTOR] = b"\xff" * SECTOR
    staged[TARGET + SECTOR : TARGET + 2 * SECTOR] = b"\x55" * SECTOR
    require(torn == staged, "Unexpected partial sector erase")
    # Cut again one operation later, when even the bank identity is torn.
    header = execute(prepared, "header-cut", operations + 3)
    staged[TARGET + SECTOR : TARGET + 2 * SECTOR] = b"\xff" * SECTOR
    damaged = bytearray(staged)
    damaged[TARGET : TARGET + SECTOR] = bytes(b | 0x55 for b in staged[TARGET : TARGET + SECTOR])
    require(header == damaged, "Missed the bank identity cut")
    staged[SLOT : TARGET + BANK] = b"\xff" * (BANK - PREFIX)
    staged[LOG] = 0
    source = root / "erase-cut/state"
    writes = restart(source, "warm", staged)
    require(
        writes > 0 and restart(source, "cold", staged, cold=True) == writes, "RAM-dependent replay"
    )
    require(
        restart(root / "header-cut/state", "header-cold", staged, cold=True) > 0,
        "Missing recovery of the native bank identity",
    )
    recall(root / "warm/state", "old-note", b"A")
    print("Warm and cold boots restored the old value after a torn erase", flush=True)

    def pressure(size: int) -> Path:
        phase = root / f"filled-{size}"
        transfer(
            args,
            phase,
            prepared,
            args.build,
            "UNUSED",
            installed=True,
            execute=False,
            remote_commands=["-95 CF HOME CLEAR", f"{{ {size} }} 0. CON 'HPCFILL' STO"],
            execution_ms=7500,
        )
        state = phase / "state"
        read = reader(state)
        verify_zero_real_array(read, b"HPCFILL", size)
        require(0 < 5 * read(0x80E9B) < 2 * 65536, "Expected less than 64 KiB free")
        return state

    # Check launch-time refusal separately from a restart under pressure.
    low = pressure(21500)
    require(
        execute(low, "refused", status=400 + errno.ENOMEM) == full
        and verify_busy_reads(args, root / "refused") == 0,
        "Low-memory rejection changed Flash",
    )
    verify_zero_real_array(reader(root / "refused/state"), b"HPCFILL", 21500)
    filled = pressure(21000)
    shutil.copyfile(root / "header-cut/state/flash", filled / "flash")
    require(restart(filled, "limited", staged) > 0, "No replay under RAM pressure")
    verify_zero_real_array(reader(root / "limited/state"), b"HPCFILL", 21000)

    # Interrupt deletion of the old status after the new body is visible.
    total = verify_busy_reads(args, root / "saved")
    partial = execute(prepared, "commit-cut", total - 1)
    require(partial[old] == 0x02 and partial[SLOT + 44] == 0x53, "Missed the old status cut")
    require(restart(root / "commit-cut/state", "commit", saved) > 0, "Unfinished intent on restart")

    # Exercise the next save after exhausting a complete page of log entries.
    full_log(prepared, root / "used", saved)
    require(execute(root / "used", "reuse") == saved, "Log reuse changed the final allocation")
    check_editor(
        args,
        root / "editor",
        before,
        LOG,
        resident=True,
        transfer=transfer,
        emulator=emulator,
        completed=completed,
        verify_busy_reads=verify_busy_reads,
    )
    return slot, size


def run_application(
    args: argparse.Namespace,
    clean: Path,
    *,
    transfer: Callable[..., None],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
) -> None:
    # Both launchers start from independent copies of the clean ROM. They
    # use separate saved states, USB bridges and output directories.
    with ThreadPoolExecutor(max_workers=1) as executor:
        ordinary = executor.submit(
            check_ordinary_launcher,
            args,
            clean,
            transfer=transfer,
            emulator=emulator,
            completed=completed,
            verify_busy_reads=verify_busy_reads,
        )
        slot, size = check_resident_launcher(
            args,
            clean,
            transfer=transfer,
            emulator=emulator,
            completed=completed,
            verify_busy_reads=verify_busy_reads,
        )
        ordinary.result()

    result = {
        "status": "pass",
        "model": args.model,
        "suite": "application",
        "library": slot,
        "bytes": size,
        "automatic_replacement": True,
        "last_backup_compaction": True,
        "later_config_recall": True,
        "direct_replacement_order": True,
        "refused_pinned_target": True,
        "refused_earlier_configuration": True,
        "refused_unusable_reservation": True,
        "retired_enrollment": True,
        "stock_recall": ["old", "new"],
        "warm_and_cold": True,
        "bank_identity_rebuilt": True,
        "retained_user_array": 21000,
        "refused_low_memory": True,
        "restored_library": 1023,
        "ordinary_port1_edit": True,
        "shared_launcher_recovered": True,
        "startup_recalled_old_note": True,
        "user_startup_preserved": True,
        "commit_restart": True,
        "log_reuse": True,
        "notebook_full_port": ["ARMToolbox", "Port 1"],
    }
    (args.output / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    print("PASS: installed SDK Port 2 application, recovery and log reuse", flush=True)
