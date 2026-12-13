"""Verify fresh selected-slot library storage and Stock restart discovery."""

from __future__ import annotations

import argparse
import shutil
import struct
import subprocess
import zlib
from collections.abc import Callable
from contextlib import AbstractContextManager
from pathlib import Path
from typing import Any

from installation import LIBRARY_ID, TARGET, fixture, verify_probe
from recovery_verify import (
    home_string,
    installed_recovery,
    require,
    require_stock_pc,
    symbol_offsets,
)
from reservation import reader


def staged_records(
    flash: bytes,
    journal: int,
    authority: int,
    *,
    target: int = TARGET,
    sector: bytes | bytearray | None = None,
) -> dict[int, bytearray]:
    capsule = bytearray.fromhex("7e362030") + b"HPCSECT1"
    capsule += struct.pack("<3I", journal, target, 4096)
    capsule += flash[target : target + 4096] if sector is None else sector
    crc = zlib.crc32(capsule[1:])
    capsule += struct.pack("<I", crc)
    permission = bytearray.fromhex("7f3e0040") + b"HPCAUTH1"
    permission += struct.pack("<4I", authority, journal, target, crc)
    permission += struct.pack("<I", zlib.crc32(permission[1:]))
    return {journal: capsule, authority: permission}


def verify_storage(
    before: Path,
    after: Path,
    build: Path,
    nm: str | Path,
    *,
    make_fixture: Callable[..., tuple[bytes, bytes, dict[str, Any]]] = fixture,
    image: str = "installation-store",
    staged: bool = False,
    closed: bool = False,
    existing_slot: int | None = None,
    active: bool = False,
    target: int = TARGET,
    sector: bytes | bytearray | None = None,
    reclaim_bank: int | None = None,
) -> tuple[int, bytes, int]:
    require(not closed or staged, "Closed installation requires staged records")
    require(not active or (staged and not closed), "Activation requires an open staged transaction")
    require(existing_slot is None or staged, "Existing root requires a transaction witness")
    prior = (before / "flash").read_bytes()
    actual = (after / "flash").read_bytes()
    changed = [i for i, (a, b) in enumerate(zip(prior, actual, strict=True)) if a != b]
    require(changed, "Selected-slot witness did not store a library")
    slot = changed[0] if existing_slot is None else existing_slot
    _, original, layout = make_fixture()
    if staged and existing_slot is None:
        from prepare import free_tail

        candidates = [free_tail(prior, bank) for bank in range(0x140000, 0x200000, 0x20000)]
        candidates = [at for at in candidates if actual[at : at + 32] == original[:32]]
        require(
            len(candidates) == 1,
            "Expected exactly one new recovery root at a native tail",
        )
        slot = candidates[0]
    require(
        0x140105 <= slot < 0x200000
        and slot % 4 == 1
        and slot + len(original) < (slot & ~0x1FFFF) + 0x20000,
        "Stored library leaves a user-bank allocation",
    )
    require(
        slot + len(original) <= target or slot >= target + 4096,
        "Stored library overlaps the planned transaction target",
    )
    record = actual[slot : slot + len(original)]

    def word(at: int) -> int:
        return sum(
            ((record[(at + i) // 2] >> (4 * ((at + i) & 1))) & 15) << (4 * i) for i in range(8)
        )

    journal = word(layout["recovery_binding_nibble"] + 16)
    authority = word(layout["recovery_binding_nibble"] + 24)
    extra = {}
    if "admission_creation_nibble" in layout:
        extra["claim_slot"] = word(layout["admission_creation_nibble"])
    if reclaim_bank is not None:
        require(
            all(
                at & ~0x1FFFF != reclaim_bank
                for at in (slot, journal, authority, extra["claim_slot"])
            ),
            "Reclaim installation reserved storage in the target bank",
        )
    library, expected, _ = make_fixture(journal_slot=journal, authority_slot=authority, **extra)
    require(record == expected, "Stored record differs from independently rebound library")
    require(
        prior[slot : slot + len(record)]
        == (b"\xff" * len(record) if existing_slot is None else record),
        "Storage overwrote data or changed the registered root",
    )
    expected_flash = bytearray(prior)
    expected_flash[slot : slot + len(record)] = record
    if staged:
        from creation import creation_record

        name = layout["reservation"]["name"].encode("ascii")
        capacity = layout["reservation"]["bytes"]

        records = staged_records(prior, journal, authority, target=target, sector=sector)
        if active:
            records[authority][0] = 0x7E
        for address, data in records.items():
            if closed:
                data[:4] = b"\0" + (2 * len(data) - 2).to_bytes(3, "little")
            expected_flash[address : address + len(data)] = data
        identity_at = 8 + layout["identity_object_nibble"]
        identity = b"".join(word(identity_at + 8 * i).to_bytes(4, "little") for i in range(12))
        crc = int.from_bytes(records[journal][-4:], "little")
        binding = b"HPCMEM2\0" + identity
        binding += struct.pack("<6I", slot, journal, authority, target, crc, capacity)
        claim = extra["claim_slot"]
        expected_flash[claim : claim + 240] = creation_record(
            binding, name, claim, 0 if closed else 0x7E
        )
        resource = binding + bytes((i * 37 + 11) & 255 for i in range(80, capacity))
        if closed:
            from reservation import require_absent

            require_absent(reader(after), name)
        else:
            require(
                home_string(reader(after), name) == resource,
                "Created resource differs from the exact bound snapshot",
            )
    base = verify_probe(
        before, after, build, nm, 0, slot, image=image, expected_flash=expected_flash
    )
    symbols = symbol_offsets(build / (image + ".elf"), nm)
    ram = (after / "sram").read_bytes()
    if active:
        require(
            struct.unpack_from("<2I", ram, base + symbols["storage_activation_result"]) == (0, 0),
            "Registered activation lost its fresh receipt or repeated a write",
        )
    if existing_slot is not None:
        require(
            struct.unpack_from("<I", ram, base + symbols["storage_registered_admission_result"])[0]
            == 0,
            "Registered fresh creation failed staged admission",
        )
    if closed:
        require(
            struct.unpack_from("<6I", ram, base + symbols["storage_cleanup_result"]) == (0,) * 6,
            "Real installation cleanup or its idempotent repeat failed",
        )
        require(
            struct.unpack_from("<2I", ram, base + symbols["resource_receipt"]) == (0, 0),
            "Cleanup did not consume its original creation receipt",
        )
    if staged:
        require(
            struct.unpack_from("<6I", ram, base + symbols["storage_stage_result"]) == (0,) * 6,
            "Real root installation did not complete receipt-gated resource creation",
        )
    require(
        struct.unpack_from("<4I", ram, base + symbols["preparation_result"])
        == (0, slot, journal, authority),
        "Storage departed from prepared coordinates",
    )
    if extra:
        claim = extra["claim_slot"]
        require(
            struct.unpack_from("<I", ram, base + symbols["preparation_creation_slot"])[0] == claim,
            "Stored claim coordinate differs from preparation",
        )
        extents = [(slot, len(record)), (journal, 4124), (authority, 32), (claim, 240)]
        for index, (address, size) in enumerate(extents):
            require(
                0x140105 <= address < 0x200000
                and address % 4 == 1
                and address % 0x20000 >= 0x105
                and address + size < (address & ~0x1FFFF) + 0x20000,
                "Stored binding extent leaves native allocation space",
            )
            require(
                address + size <= target or address >= target + 4096,
                "Stored binding extent overlaps target",
            )
            require(
                prior[address : address + size]
                == (record if index == 0 and existing_slot is not None else b"\xff" * size),
                "Stored binding extent was not erased",
            )
            for other, length in extents[:index]:
                require(
                    address + size <= other or other + length <= address,
                    "Stored binding extents overlap",
                )
    at = base + symbols["prepared_library"]
    if staged:
        require(
            symbols["prepared_library"] == symbols["expected_library"],
            "Template copy was not reused",
        )
        require(
            ram[at + 17 : at + 17 + len(resource)] == resource,
            "Reused template buffer does not retain the immutable resource snapshot",
        )
    else:
        require(ram[at : at + len(record)] == record, "Stored and prepared records differ")
    result, operations = struct.unpack_from("<2I", ram, base + symbols["storage_result"])
    require(
        result == 0 and operations > 0,
        "Native storage did not report successful programming",
    )
    return slot, library, operations


def run_storage(
    args: argparse.Namespace,
    clean: Path,
    root: Path,
    *,
    transfer: Callable[..., None],
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    verify_busy_reads: Callable[[argparse.Namespace, Path], int],
) -> None:
    stored = root / "selected-storage"
    transfer(
        args,
        stored,
        clean,
        args.build,
        "STORELIB",
        package_name="installation-store.hp",
    )
    slot, library, operations = verify_storage(clean, stored / "state", args.build, args.nm)
    require(
        verify_busy_reads(args, stored) == operations,
        "Storage bypassed expected Flash polling",
    )
    restart = root / "selected-storage-restart"
    restart_storage(args, stored, restart, library, slot, emulator=emulator, completed=completed)
    print(
        "Native prepared library stored at selected slot and discovered after restart",
        flush=True,
    )
    cut = root / "interrupted-storage"
    transfer(
        args,
        cut,
        clean,
        args.build,
        "STORECUT",
        power_cut=(operations, 1, 0x0400),
        package_name="installation-store.hp",
    )
    interrupted = (cut / "state/flash").read_bytes()
    complete = (stored / "state/flash").read_bytes()
    require(
        interrupted[slot] == 0xFB
        and interrupted[:slot] == complete[:slot]
        and interrupted[slot + 1 :] == complete[slot + 1 :],
        "Final library commit cut did not isolate the unpublished status",
    )
    reset = root / "interrupted-storage-restart"
    reset.mkdir()
    shutil.copytree(cut / "state", reset / "state")
    with emulator(args, reset, "10000 capture home\n12000 finish-install\n", ["--reset"]) as child:
        completed(child, 90)
    require_stock_pc(reset / "state")
    require(
        (reset / "state/flash").read_bytes() == interrupted,
        "Stock restart changed the interrupted library",
    )
    read, original = reader(reset / "state"), reader(clean)
    count = original(0x8611D, 3)
    require(
        read(0x8611D, 3) == count
        and all(read(0x86120 + 16 * i, 16) == original(0x86120 + 16 * i, 16) for i in range(count)),
        "Stock restart registered an unpublished library",
    )
    cleanup = root / "interrupted-storage-cleanup"
    transfer(
        args,
        cleanup,
        reset / "state",
        args.build,
        "CLEANLIB",
        package_name="installation-cleanup.hp",
    )
    cleaned = verify_cleanup(reset / "state", cleanup / "state", args.build, args.nm, slot)
    require(
        cleaned == 3 and verify_busy_reads(args, cleanup) == cleaned,
        "Interrupted library cleanup bypassed expected Flash polling",
    )
    print(
        "Interrupted library commit abandoned without changing other Flash or catalog",
        flush=True,
    )


def restart_storage(
    args: argparse.Namespace,
    stored: Path,
    restart: Path,
    library: bytes,
    slot: int,
    *,
    emulator: Callable[..., AbstractContextManager[subprocess.Popen[bytes]]],
    completed: Callable[[subprocess.Popen[bytes], int], None],
    library_id: int = LIBRARY_ID,
    staged_pair: tuple[int, int] | None = None,
) -> None:
    restart.mkdir()
    shutil.copytree(stored / "state", restart / "state")
    with emulator(
        args, restart, "10000 capture home\n12000 finish-install\n", ["--reset"], flash_busy=True
    ) as child:
        completed(child, 90)
    state = restart / "state"
    verify_storage_restart(stored / "state", state, library, slot, library_id, staged_pair)


def verify_storage_restart(
    before: Path,
    state: Path,
    library: bytes,
    slot: int,
    library_id: int,
    staged_pair: tuple[int, int] | None = None,
) -> None:
    require_stock_pc(state)
    flash = (state / "flash").read_bytes()
    require(
        flash == (before / "flash").read_bytes(),
        "Stock restart changed the stored library",
    )
    if staged_pair is not None:
        # Only the two exact, independently reconstructed unarmed records may
        # appear as native tombstones to the allocation/catalog verifier.
        visible = bytearray(flash)
        for address, data in staged_records(flash, *staged_pair).items():
            require(flash[address : address + len(data)] == data, "Staged record changed")
            cursor = (address & ~0x1FFFF) + 0x105
            while cursor < address:
                extent = (int.from_bytes(flash[cursor + 1 : cursor + 4], "little") & 0xFFFFF) + 2
                require(
                    extent >= 8 and extent % 8 == 0 and cursor + extent // 2 <= address,
                    "Staged record is not at a native allocation boundary",
                )
                cursor += extent // 2
            require(cursor == address, "Staged record precedes native allocation space")
            visible[address] = 0
        flash = bytes(visible)
    found, _ = installed_recovery(flash, library, library_id, TARGET, read=reader(state))
    require(found == slot, "Stock restart did not discover the exact stored library")


def verify_cleanup(before: Path, after: Path, build: Path, nm: str | Path, slot: int) -> int:
    prior = (before / "flash").read_bytes()
    status, metadata = prior[slot], prior[slot + 3]
    require(status != 0x53, "Cleanup fixture must never abandon a live library")
    expected = bytearray(prior)
    expected[slot] = 0
    expected[slot + 3] &= 15
    base = verify_probe(
        before,
        after,
        build,
        nm,
        0,
        0xFFFFFFFF,
        image="installation-cleanup",
        expected_flash=expected,
    )
    symbols = symbol_offsets(build / "installation-cleanup.elf", nm)
    result, operations = struct.unpack_from(
        "<2I", (after / "sram").read_bytes(), base + symbols["storage_result"]
    )
    needed = (
        int(bool(metadata & 0xF0)) + int(status != 0 and status & 0x53 == 0x53) + int(status != 0)
    )
    require(
        result == 0 and operations == needed,
        "Cleanup did not follow bounded header transition",
    )
    return int(operations)
