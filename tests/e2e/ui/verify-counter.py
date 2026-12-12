#!/usr/bin/env python3
"""Exercise the real C++ counter on Stock and verify the next UserRPL command."""

import argparse
import json
from pathlib import Path
import runpy
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "harness"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "code-relocation"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "port-recovery"))
from run import transfer
from verify import home_string, require
from call_roots import catalog_records
from stock_caller import occupied, snapshot, verify_stack


E2E = Path(__file__).resolve().parents[1]
ACTIONS = """5200 capture zero
5900 tap enter
7100 capture one
8000 tap enter
9200 capture two
10000 tap down
11000 tap enter
12200 capture reset
13200 tap up
14400 capture again
15100 tap down
15900 tap down
17000 capture quit
17800 tap {key}
"""
FRAMES = {
    "zero": (0, 1),
    "one": (1, 1),
    "two": (2, 1),
    "reset": (0, 2),
    "again": (0, 1),
    "quit": (0, 3),
}


def check_frames(phase):
    labels = runpy.run_path(str(E2E / "notebook/verify.py"))
    font = labels["font_rows"](E2E.parents[1] / "runtime/fonts/generated/newrpl_6a.S")
    for frame, (count, focus) in FRAMES.items():
        path = phase / f"stock-{frame}.pgm"
        expected = bytearray([255] * (131 * 80))
        for index, text in enumerate((f"Count: {count}", "Add one", "Reset", "Quit")):
            # One pixel of padding in the column, one in each label, with
            # a one-pixel gap between consecutive eight-pixel controls.
            top = 1 + index * 9
            pixels = labels["line_pixels"](font, text)
            for row in range(6):
                begin = (top + 1 + row) * 131 + 2
                expected[begin : begin + 127] = pixels[row * 131 : row * 131 + 127]
            if index == focus:
                for row in range(8):
                    begin = (top + row) * 131 + 1
                    if row in (0, 7):
                        expected[begin : begin + 129] = bytes(129)
                    else:
                        expected[begin] = expected[begin + 128] = 0
        require(
            path.read_bytes() == b"P5\n131 80\n255\n" + expected,
            f"Wrong counter label or focus in {path}",
        )


def verify(args):
    args.output.mkdir(parents=True)
    args.profile = json.loads((E2E / "targets" / f"{args.model}.json").read_text())
    args.flash_busy_reads = 0
    source = args.state
    flash = (source / "flash").read_bytes()
    before, bank = snapshot(source, flash)
    for key in ("enter", "on"):
        phase = args.output / key
        # Enter used to duplicate the top stack object. ON could abort the
        # following STO. Use a distinct completion value on the second run.
        commands = [
            '-95 CF HOME CLEAR "CallerA" "CallerB"',
            r"""\{171} 'CPPUI' RCL PrRUN "%s" 'HPCDONE' STO \{187}""" % key,
        ]
        transfer(
            args,
            phase,
            source,
            args.launcher.parent,
            "CPPUI",
            package_name=args.launcher.name,
            installed=key == "on",
            remote_commands=commands,
            actions=ACTIONS.format(key=key),
            execution_ms=24000,
        )
        source = phase / "state"
        check_frames(phase)
        read, after = snapshot(source, flash)
        require(home_string(read, b"HPCDONE") == key.encode(), f"Caller interrupted by {key}")
        verify_stack(read)
        require(occupied(bank) == occupied(after), "Counter changed Port 1")
        require(catalog_records(before) == catalog_records(read), "Counter changed library catalog")
        print(f"PASS: {args.model} counter frames, {key} release and caller resume", flush=True)
    result = {"model": args.model, "frames_per_run": len(FRAMES), "exits": ["enter", "on"]}
    (args.output / "result.json").write_text(json.dumps(result, indent=2) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--target", dest="model", choices=("hp49gplus", "hp50g"), required=True)
    for option in ("state", "dist", "launcher", "output"):
        parser.add_argument(f"--{option}", type=lambda path: Path(path).resolve(), required=True)
    verify(parser.parse_args())
