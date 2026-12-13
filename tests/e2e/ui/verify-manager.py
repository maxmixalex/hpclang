#!/usr/bin/env python3
"""Operate the standalone C device manager with Stock key events."""

from __future__ import annotations

import runpy
import sys
from pathlib import Path

E2E = Path(__file__).resolve().parents[1]
for directory in ("harness", "code-relocation", "port-recovery"):
    sys.path.insert(0, str(E2E / directory))
from recovery_verify import require
from stock_caller import verify_example

SCAN = """4000 tap enter
4800 capture connected
5200 tap down
6100 tap enter
7300 capture failed
8100 tap enter
9600 capture before
10500 tap enter
11700 capture wave
12800 tap on
"""
OFFLINE = """3200 capture offline
4000 tap down
5000 tap down
6100 capture before
6800 tap enter
7800 capture wave
8600 tap down
9700 capture exit
10500 tap enter
"""


def check_frames(phase: Path) -> int:
    labels = runpy.run_path(str(E2E / "notebook/verify.py"))
    font = labels["font_rows"](E2E.parents[1] / "runtime/fonts/generated/newrpl_6a.S")
    waveform = runpy.run_path(str(E2E / "ui/verify.py"))["waveform"]

    def frame(name: str) -> bytes:
        path = phase / f"stock-{name}.pgm"
        data = path.read_bytes()
        header = b"P5\n131 80\n255\n"
        require(data.startswith(header) and len(data) == len(header) + 131 * 80, f"Bad LCD: {path}")
        return data[len(header) :]

    def caption(pixels: bytes, title: str, x: int, y: int) -> None:
        expected = labels["line_pixels"](font, title)
        width = sum(font[ord(ch)][4] for ch in title)
        for row in range(6):
            start = (row + y) * 131 + x
            require(
                pixels[start : start + width] == expected[row * 131 : row * 131 + width],
                f"{phase}: missing {title!r} at {x},{y}",
            )

    before, after = frame("before"), frame("wave")
    if phase.name == "on":
        caption(frame("connected"), "Connected", 18, 8)
        failed = frame("failed")
        caption(failed, "Scan failed (demo)", 0, 52)
        caption(failed, "Retry", 2, 61)
        caption(before, "Device 1", 0, 16)
    else:
        caption(frame("offline"), "Offline", 18, 8)
        caption(frame("exit"), "Exit", 2, 73)
    caption(before, "Change wave", 2, 73)
    # The focused button fixes the canvas at rows 46 through 69.
    for revision, pixels in enumerate((before, after), 1):
        waveform(pixels, 46, phase, stride=131, revision=revision)
    require(
        before[: 46 * 131] == after[: 46 * 131] and before[70 * 131 :] == after[70 * 131 :],
        f"{phase}: wave change damaged another control",
    )
    return 4


if __name__ == "__main__":
    verify_example(__doc__, "UIDEMO", {"on": SCAN, "enter": OFFLINE}, 18000, check_frames)
