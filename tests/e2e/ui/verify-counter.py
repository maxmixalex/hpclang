#!/usr/bin/env python3
"""Exercise the real C++ counter on Stock and verify the next UserRPL command."""

from __future__ import annotations

import runpy
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "harness"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "code-relocation"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "port-recovery"))
from recovery_verify import require
from stock_caller import verify_example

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


def check_frames(phase: Path) -> int:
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
    return len(FRAMES)


if __name__ == "__main__":
    scenarios = {key: ACTIONS.format(key=key) for key in ("enter", "on")}
    verify_example(__doc__, "CPPUI", scenarios, 24000, check_frames)
