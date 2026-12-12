#!/usr/bin/env python3
"""Run the Port 1 installation example and its conflict path on Stock."""

import argparse
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "code-relocation"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "port-recovery"))
from run import transfer
from verify import home_string, native_words, require, require_stock_pc
from call_roots import attachment_records, catalog_records, port1_word, verify_bindings


E2E = Path(__file__).resolve().parents[1]
# Independent native encoding of library X, including its message and CRC.
LIBRARY = (
    "04b2027000108510ff300000f000000000000008e92074000c2a20100001000033000"
    "860736c616e67602c696262716279702d6563737167656baed"
)
PROGRAM = r"""\{171} "HPCP1" 0. IF 'XYZP1' RCL PrRUN THEN 1 STO 1023. ATTACH ELSE DROP END \{187}"""


def snapshot(state, flash):
    require_stock_pc(state)
    require((state / "flash").read_bytes() == flash, "Installation changed Flash")
    ram = (state / "sram").read_bytes()
    return native_words(ram, flash), ram[0x20000:0x40000]


def occupied(bank):
    # The launcher can use free ERAM. Compare only native records, including
    # those left by the preceding port-library lifecycle.
    at = 0x40000
    while prologue := port1_word(bank, at):
        size = 5 + port1_word(bank, at + 5)
        require(prologue in (0x2B40, 0x2B62) and size >= 24, "Invalid Port 1 record")
        at += size
    require(port1_word(bank, at, 6) == 0, "Invalid Port 1 terminator")
    return "".join(f"{port1_word(bank, i, 1):x}" for i in range(0x40000, at))


def verify_stack(read):
    top = read(0x806F8)
    require(read(0x806FD) == top + 15 and not read(top + 10), "Unexpected caller stack depth")
    for slot, text in ((top, b"CallerB"), (top + 5, b"CallerA")):
        obj = read(slot)
        require(read(obj) == 0x2A2C and read(obj + 5) == 5 + 2 * len(text), "Expected string")
        value = bytes(read(obj + 10 + i * 2, 2) for i in range(len(text)))
        require(value == text, "Caller stack changed")


def other_bindings(read):
    # Growing the catalog can move RAM wrappers. Compare their contents.
    def table(field):
        return read(field, 15) if field >= 0x80000 else field

    return [(n, table(a), table(b)) for n, a, b in attachment_records(read) if n != 1023]


def verify(args):
    args.output.mkdir(parents=True, exist_ok=True)
    args.profile = json.loads((E2E / "targets" / f"{args.model}.json").read_text())
    args.flash_busy_reads = 0
    source = args.state
    flash = (source / "flash").read_bytes()
    before, eram = snapshot(source, flash)
    original = occupied(eram)
    port0 = before(0x80716)
    original_records = catalog_records(before)
    records = original_records
    home = [row[0] for row in attachment_records(before)]
    require(275 in home and 1023 not in home, "Expected ARMToolbox and a free HOME ID 1023")
    require(all(row[0] != 1023 for row in records), "Library 1023 already registered")
    selector = before(0x26C39)
    installed_rows = None
    for retry in (False, True):
        phase = args.output / ("retry" if retry else "install")
        commands = (
            [
                "IFERR #3FF01h DOERR THEN ERRM 'LIBMSG' STO END",
                PROGRAM.replace("ELSE DROP", """ELSE DROP "SKIP" 'DUPR' STO"""),
            ]
            if retry
            else ['-95 CF HOME CLEAR "CallerA" "CallerB"', PROGRAM]
        )
        transfer(
            args,
            phase,
            source,
            args.launcher.parent,
            "XYZP1",
            package_name=args.launcher.name,
            installed=retry,
            remote_commands=commands,
        )
        source = phase / "state"
        read, bank = snapshot(source, flash)
        verify_stack(read)
        require(occupied(bank) == original + LIBRARY, "Unexpected Port 1 contents")
        require(
            read(0x80716) == port0
            and all(read(i, 1) == before(i, 1) for i in range(port0, 0x100000)),
            "Port 0 contents changed",
        )
        if not retry:
            # Stock also discovers previously stored, inactive libraries on STO.
            # Preserve old bindings and freeze the resulting catalog for the retry.
            current = catalog_records(read)
            numbers = [row[0] for row in current]
            require(numbers == sorted(set(numbers)), "Duplicate or unordered catalog")
            require(set(original_records) <= set(current), "Stock replaced a catalog binding")
            records = [row for row in current if row[0] != 1023]
        verify_bindings(records, read, bank=bank, selector=selector, number=1023)
        rows = attachment_records(read)
        require([row[0] for row in rows] == sorted(home + [1023]), "Unexpected HOME attachments")
        require(other_bindings(read) == other_bindings(before), "Existing HOME tables changed")
        _, first, message = next(row for row in rows if row[0] == 1023)
        header = next(row[1] for row in catalog_records(read) if row[0] == 1023)
        require(
            not first
            and (read(message), read(message + 5), read(message + 10))
            == (0x2BAA, header + 8 + 15, selector),
            "Invalid Port 1 message wrapper",
        )
        if retry:
            require(rows == installed_rows, "Retry changed HOME bindings")
            require(home_string(read, b"DUPR") == b"SKIP", "Retry did not skip installation")
            require(home_string(read, b"LIBMSG") == b"hpclang library message", "Wrong message")
        else:
            installed_rows = rows
    result = dict(
        target=args.model,
        library=1023,
        installed=True,
        attached=True,
        retry_skipped=True,
        rediscovered_libraries=[row[0] for row in records if row not in original_records],
        preserved_port1_nibbles=len(original),
        stack_preserved=True,
        flash_unchanged=True,
    )
    (args.output / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    print(f"PASS: {args.model} Stock Port 1 install, attachment and conflict retry", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--target", dest="model", choices=("hp49gplus", "hp50g"), required=True)
    for option in ("state", "dist", "launcher", "output"):
        parser.add_argument(f"--{option}", type=lambda path: Path(path).resolve(), required=True)
    verify(parser.parse_args())
