#!/usr/bin/env python3
"""Run three native library configuration programs during Stock startup."""

from __future__ import annotations

import argparse
import json
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "harness"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "code-relocation"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "port-recovery"))
from application import reset_stock
from call_roots import attachment_records, catalog_records, verify_bindings
from prepare import free_tail
from recovery_verify import home_string, installed_recovery, nibbles, require
from reservation import packager
from run import completed, emulator, transfer
from stock_caller import attachment_bindings, occupied, snapshot, verify_stack
from template import retry_record

E2E = Path(__file__).resolve().parents[1]
IDS = (1024, 1025, 1026)
NAMES = (b"READY0", b"READY1", b"READY2")


def fixtures() -> list[bytes]:
    # Stock-compiled « "done" 'READY0' STO 1024. ATTACH » on each port.
    # Only the final variable character and the units digit differ. The
    # envelope builder supplies the relative CONFIG offset and library CRC.
    pack = packager()
    images = []
    for number, key in zip(IDS, NAMES, strict=False):
        program = (
            "d9d209b983c2a20d000046f6e656fe98384e2060"
            + nibbles(key)
            + "41a83937e33392030000000000"
            + str(number % 10)
            + "201046be34d983b2130"
        )
        images.append(pack._configuration_library(program, number))
    return images


def execute(args: argparse.Namespace, source: Path, *, active: bool) -> Path:
    phase: Path = args.output / ("check" if active else "store")
    commands = ['-95 CF HOME CLEAR "CallerA" "CallerB"']
    if not active:
        commands.extend(f""""wait" '{name.decode()}' STO""" for name in NAMES)
    commands.append(r"\{171} 'CFGS' RCL 'XYZCF' RCL PrRUN 'STATUS' STO \{187}")
    transfer(
        args,
        phase,
        source,
        args.output,
        "XYZCF",
        installed=active,
        remote_commands=commands,
        package_name="application.hp",
        extra_files=[] if active else [("INPUT.HP", "CFGS")],
    )
    return phase / "state"


def check(args: argparse.Namespace) -> None:
    args.profile = json.loads((E2E / f"targets/{args.model}.json").read_text())
    args.flash_busy_reads = 0
    args.output.mkdir(parents=True)
    images = fixtures()
    files = b"".join(images)
    # A binary string transports the library files without Stock unpacking them.
    header = (0x2A2C | ((5 + 2 * len(files)) << 20)).to_bytes(5, "little")
    (args.output / "INPUT.HP").write_bytes(b"HPHP49-C" + header + files)
    shutil.copyfile(args.launcher, args.output / "application.hp")

    flash = (args.state / "flash").read_bytes()
    before, bank = snapshot(args.state, flash)
    original = catalog_records(before)
    original_home = attachment_records(before)
    require(275 in [r[0] for r in original_home], "Expected an installed ARMToolbox")
    require(not any(r[0] in IDS for r in original + original_home), "Fixture ID in use")

    # Stock also rediscovers pre-existing RAM libraries at reset. Establish
    # their real bindings on a separate boot without running the application.
    def restart(source: Path, name: str) -> Path:
        phase: Path = args.output / name
        shutil.copytree(source, phase / "state")
        reset_stock(args, phase, emulator=emulator, completed=completed)
        return phase / "state"

    control, _ = snapshot(restart(args.state, "control"), flash)
    baseline = catalog_records(control)
    require(not any(r[0] in IDS for r in baseline), "Stored fixture ID in use")
    objects = [nibbles(file[8:]) for file in images]
    objects = [data[: 5 + int(data[5:10][::-1], 16)] for data in objects]
    port0 = before(0x80716) - len(objects[0])
    ram = occupied(bank) + objects[1]
    slot = free_tail(flash, 0x140000)
    # Four header bytes, native payload, then erased padding to a word boundary.
    size = (4 + len(images[2][8:]) + 3) & ~3
    allocation = retry_record(0x2B40, objects[2][5:-4], size)
    expected_flash = flash[:slot] + allocation + flash[slot + len(allocation) :]

    def verify(state: Path, status: bytes, *, configured: bool, caller: bool) -> None:
        read, bank = snapshot(state, expected_flash)
        if caller:
            verify_stack(read)
        else:
            require(read(0x806FD) - read(0x806F8) == 5, "Unexpected stack after restart")
        actual = home_string(read, b"STATUS")
        require(actual == status, f"Application returned {actual!r}")
        require(home_string(read, b"CFGS") == files, "HOME input changed")
        for key in NAMES:
            expected = b"done" if configured else b"wait"
            require(home_string(read, key) == expected, f"Wrong startup marker for {key!r}")
        require(read(0x80716) == port0, "Wrong Port 0 allocation")
        require(
            all(read(port0 + i, 1) == int(value, 16) for i, value in enumerate(objects[0])),
            "Wrong Port 0 library",
        )
        require(
            all(read(i, 1) == before(i, 1) for i in range(before(0x80716), 0x100000)),
            "Port 0 data changed",
        )
        require(occupied(bank) == ram, "Port 1 contents changed")
        records = catalog_records(read)
        home = attachment_records(read)
        if not configured:
            require(records == original and home == original_home, "Premature registration")
            require(attachment_bindings(read) == attachment_bindings(before), "HOME tables changed")
            return
        require(
            [row for row in records if row[0] not in IDS] == baseline, "Unrelated catalog change"
        )
        for port, number in enumerate(IDS[:2]):
            verify_bindings(
                [r for r in records if r[0] != number],
                read,
                bank=bank if port else None,
                selector=before(0x26C39),
                number=number,
            )
        installed_recovery(expected_flash, images[2], IDS[2], None, read=read)
        require(
            attachment_bindings(read, exclude=IDS) == attachment_bindings(control),
            "Other HOME attachments changed",
        )
        require(
            [r for r in home if r[0] in IDS] == [(i, 0, 0) for i in IDS], "Missing HOME attachment"
        )

    stored = execute(args, args.state, active=False)
    verify(stored, b"Stored", configured=False, caller=True)
    boot = restart(stored, "boot")
    verify(boot, b"Stored", configured=True, caller=False)
    checked = execute(args, boot, active=True)
    verify(checked, b"Active", configured=True, caller=True)
    result = {
        "model": args.model,
        "configured": list(IDS),
        "protected_after_restart": True,
        "resized_older_backup": True,
    }
    (args.output / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    print(
        f"PASS: {args.model} Port 0 resize, Stock CONFIG, HOME attachment and active library protection"
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--target", dest="model", choices=("hp49gplus", "hp50g"), required=True)
    for option in ("state", "dist", "launcher", "output"):
        parser.add_argument(f"--{option}", type=lambda path: Path(path).resolve(), required=True)
    check(parser.parse_args())
