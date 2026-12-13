#!/usr/bin/env python3
"""Verify the Port 1 installers, removal and library conflicts on Stock."""

from __future__ import annotations

import argparse
import json
import shutil
import sys
from collections.abc import Callable
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "harness"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "code-relocation"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "port-recovery"))
from call_roots import attachment_records, catalog_records, verify_bindings
from recovery_verify import home_string, nibbles, require
from run import transfer
from stock_caller import attachment_bindings, occupied, snapshot, verify_stack

E2E = Path(__file__).resolve().parents[1]
# Independent native encoding of library X, including its message and CRC.
LIBRARY = (
    "04b2027000108510ff300000f000000000000008e92074000c2a20100001000033000"
    "860736c616e67602c696262716279702d6563737167656baed"
)
PROGRAM = r"""\{171} "HPCP1" 0. IF 'XYZP1' RCL PrRUN THEN 1 STO 1023. ATTACH ELSE DROP END \{187}"""


def other_bindings(read: Callable[..., int]) -> list[tuple[int, int, int]]:
    bindings: list[tuple[int, int, int]] = attachment_bindings(read, exclude=(1023,))
    return bindings


def install_commands(step: str, native: bool) -> list[str]:
    if native:
        program = r"""\{171} 'XYZP1' RCL PrRUN 'STATUS' STO \{187}"""
        if step == "reattach":
            return ["1023. DETACH", program]
    else:
        program = PROGRAM
    if step == "install":
        return ['-95 CF HOME CLEAR "CallerA" "CallerB"', program]
    return [
        "IFERR #3FF01h DOERR THEN ERRM 'LIBMSG' STO END",
        program if native else program.replace("ELSE DROP", """ELSE DROP "SKIP" 'DUPR' STO"""),
    ]


def other_copy(source: Path, destination: Path, original: str) -> str:
    """Change the installed message without changing the ID, layout or bindings."""
    shutil.copytree(source, destination)
    body = LIBRARY[5:-4].replace(nibbles(b"hpclang"), nibbles(b"Another"))
    require(body != LIBRARY[5:-4], "Missing example message")
    crc = 0
    for digit in body:
        crc = (crc >> 4) ^ (((crc ^ int(digit, 16)) & 15) * 0x1081)
    copy: str = LIBRARY[:5] + body + nibbles(crc.to_bytes(2, "little"))
    ram = bytearray((destination / "sram").read_bytes())
    for i, digit in enumerate(copy, len(original)):
        offset, shift = 0x20000 + i // 2, 4 * (i % 2)
        ram[offset] = (ram[offset] & ~(15 << shift)) | (int(digit, 16) << shift)
    (destination / "sram").write_bytes(ram)
    return original + copy


def verify_cache(expected: Callable[..., int], read: Callable[..., int]) -> None:
    # Stock keeps the two live display GROBs inside this arena. The command
    # and its result redraw pixels. Keep the roots, headers and all other
    # cache bytes in the comparison, including any cached bank pointers.
    start = expected(0x8611D, 3) * 16 + 0x86120
    end = expected(0x806E9)
    require(read(0x806E9) == end, "Stock cache size changed")
    pixels: set[int] = set()
    for root, data, rows, size in ((0x806D0, 0x80695, 8, 544), (0x806D5, 0x8068D, 80, 2720)):
        obj = expected(root)
        require(
            read(root) == obj
            and read(data) == expected(data) == obj + 20
            and start <= obj < obj + 20 + size <= end
            and expected(obj) == 0x2B1E
            and expected(obj + 5) == 15 + size
            and expected(obj + 10) == rows
            and expected(obj + 15) == 131,
            "Unexpected Stock display geometry",
        )
        pixels.update(range(obj + 20, obj + 20 + size))
    require(
        all(read(i, 1) == expected(i, 1) for i in range(start, end) if i not in pixels),
        "Stock cache contents changed",
    )


def verify_removal(
    args: argparse.Namespace,
    installed: Path,
    before: Callable[..., int],
    original: str,
    flash: bytes,
) -> None:
    """Exercise the separate native remover on occupied Port 1, including a conflict."""
    other = args.output / "other-copy"
    conflict = other_copy(installed, other, original)
    attached, _ = snapshot(installed, flash)
    program = r"""\{171} 'XYZRM' RCL PrRUN 'STATUS' STO \{187}"""
    for step, source, status in (
        ("conflict", other, b"Check library 1023"),
        ("remove", installed, b"Removed"),
        ("retry-remove", args.output / "remove/state", b"Already removed"),
    ):
        phase = args.output / step
        protected = step == "conflict"
        commands = []
        if protected:
            commands.append("IFERR #3FF01h DOERR THEN ERRM 'LIBMSG' STO END")
        transfer(
            args,
            phase,
            source,
            args.remover.parent,
            "XYZRM",
            package_name=args.remover.name,
            installed=step == "retry-remove",
            remote_commands=[*commands, program],
        )
        read, bank = snapshot(phase / "state", flash)
        verify_stack(read)
        require(home_string(read, b"STATUS") == status, f"Wrong removal status after {step}")
        expected = attached if protected else before
        require(
            occupied(bank) == (conflict if protected else original), f"Port 1 changed at {step}"
        )
        require(catalog_records(read) == catalog_records(expected), f"Catalog mismatch at {step}")
        require(
            attachment_records(read) == attachment_records(expected), f"HOME mismatch at {step}"
        )
        require(other_bindings(read) == other_bindings(expected), f"Other tables changed at {step}")
        verify_cache(expected, read)
        message = b"Another library message" if protected else b"hpclang library message"
        require(home_string(read, b"LIBMSG") == message, f"Wrong library message at {step}")
        verify_port0(before, read)


def verify_port0(before: Callable[..., int], read: Callable[..., int]) -> None:
    port0 = before(0x80716)
    require(
        read(0x80716) == port0 and all(read(i, 1) == before(i, 1) for i in range(port0, 0x100000)),
        "Port 0 contents changed",
    )


def run_installer(
    args: argparse.Namespace, source: Path, *, guarded: bool = False
) -> dict[str, Any] | int:
    flash = (source / "flash").read_bytes()
    before, eram = snapshot(source, flash)
    original = occupied(eram)
    original_records = catalog_records(before)
    records = original_records
    home = [row[0] for row in attachment_records(before)]
    require(275 in home and 1023 not in home, "Expected ARMToolbox and a free HOME ID 1023")
    require(all(row[0] != 1023 for row in records), "Library 1023 already registered")
    selector = before(0x26C39)
    installed_rows = None
    steps: tuple[str, ...] = (
        ("install", "retry", "reattach") if args.native else ("install", "retry")
    )
    if guarded:
        # The last lifecycle phase intentionally retains unresolved pointers.
        # It must allow the append but refuse a catalog shift.
        steps = ("install",)
    for step in steps:
        phase = args.output / ("guard" if guarded else step)
        transfer(
            args,
            phase,
            source,
            args.launcher.parent,
            "XYZP1",
            package_name=args.launcher.name,
            installed=step != "install",
            remote_commands=install_commands(step, args.native),
        )
        source = phase / "state"
        read, bank = snapshot(source, flash)
        if args.native:
            expected = b"Already attached" if step == "retry" else b"Installed"
            if guarded:
                expected = b"Stored only"
            status = home_string(read, b"STATUS")
            require(
                status == expected, f"Unexpected native installer result after {step}: {status!r}"
            )
        verify_stack(read)
        require(occupied(bank) == original + LIBRARY, "Unexpected Port 1 contents")
        verify_port0(before, read)
        if guarded:
            require(catalog_records(read) == original_records, "Refusal changed the catalog")
            require(attachment_records(read) == attachment_records(before), "Refusal changed HOME")
            require(other_bindings(read) == other_bindings(before), "Refusal changed HOME tables")
            return len(original)
        if step == "install":
            # Stock also discovers previously stored, inactive libraries on STO.
            # Preserve old bindings and freeze the resulting catalog for the retry.
            current = catalog_records(read)
            numbers = [row[0] for row in current]
            require(numbers == sorted(set(numbers)), "Duplicate or unordered catalog")
            require(set(original_records) <= set(current), "Stock replaced a catalog binding")
            records = [row for row in current if row[0] != 1023]
            if args.native:
                require(records == original_records, "C changed unrelated catalog bindings")
        verify_bindings(records, read, bank=bank, selector=selector, number=1023)
        rows = attachment_records(read)
        require([row[0] for row in rows] == sorted([*home, 1023]), "Unexpected HOME attachments")
        require(other_bindings(read) == other_bindings(before), "Existing HOME tables changed")
        _, first, message = next(row for row in rows if row[0] == 1023)
        header = next(row[1] for row in catalog_records(read) if row[0] == 1023)
        require(
            not first
            and (read(message), read(message + 5), read(message + 10))
            == (0x2BAA, header + 8 + 15, selector),
            "Invalid Port 1 message wrapper",
        )
        if step == "retry":
            require(rows == installed_rows, "Retry changed HOME bindings")
            if not args.native:
                require(home_string(read, b"DUPR") == b"SKIP", "Retry did not skip installation")
            require(home_string(read, b"LIBMSG") == b"hpclang library message", "Wrong message")
        else:
            installed_rows = rows
    if args.remover:
        verify_removal(args, source, before, original, flash)
    return {
        "target": args.model,
        "removed_and_retried": bool(args.remover),
        "protected_other_copy": bool(args.remover),
        "library": 1023,
        "installed": True,
        "installer": "C" if args.native else "UserRPL",
        "reattached": "reattach" in steps,
        "attached": True,
        "retry_skipped": True,
        "rediscovered_libraries": [row[0] for row in records if row not in original_records],
        "preserved_port1_nibbles": len(original),
        "stack_preserved": True,
        "flash_unchanged": True,
    }


def verify(args: argparse.Namespace) -> None:
    args.output.mkdir(parents=True, exist_ok=True)
    args.profile = json.loads((E2E / "targets" / f"{args.model}.json").read_text())
    args.flash_busy_reads = 0
    result = run_installer(args, args.state)
    assert isinstance(result, dict)
    if args.guarded_state:
        guard_size = run_installer(args, args.guarded_state, guarded=True)
        assert isinstance(guard_size, int)
        require(0 < result["preserved_port1_nibbles"] < guard_size, "Missing occupied Port 1 cases")
        result["refused_shift_port1_nibbles"] = guard_size
    (args.output / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    print(
        f"PASS: {args.model} Stock Port 1 {result['installer']} installation and retry", flush=True
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--target", dest="model", choices=("hp49gplus", "hp50g"), required=True)
    parser.add_argument("--native", action="store_true", help="Run the direct C installer")
    parser.add_argument("--remover", type=Path, help="Check removal, retry and same-ID refusal")
    parser.add_argument("--guarded-state", type=Path, help="Check refusal with opaque references")
    for option in ("state", "dist", "launcher", "output"):
        parser.add_argument(f"--{option}", type=lambda path: Path(path).resolve(), required=True)
    options = parser.parse_args()
    if (options.guarded_state or options.remover) and not options.native:
        parser.error("--guarded-state and --remover require --native")
    verify(options)
