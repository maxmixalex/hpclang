#!/usr/bin/env python3
"""Exercise the HPGCC window example, its timer and real key events on Stock."""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "harness"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "code-relocation"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "port-recovery"))
from stock_caller import require, verify_example


def actions(keys: bool) -> str:
    sequence = ["1170 capture first"]
    if keys:
        sequence.append("1250 tap two")
    sequence.extend(["1420 capture second", "1540 capture third"])
    if keys:
        sequence.append("1600 tap on")
    sequence.append("1850 capture early")
    return "\n".join(sequence) + "\n"


def rectangle(path: Path, top: int) -> int:
    header = b"P5\n131 80\n255\n"
    data = path.read_bytes()
    # The timer phase can vary by a frame. Check every pixel at the observed
    # position and require that it belongs to the example's 20-step path.
    left = data[len(header) :].find(b"\x00") - top * 131
    require(left in range(4, 64, 3), f"Unexpected rectangle position in {path}")
    expected = bytearray([255] * (131 * 80))
    for y in range(top, top + 10):
        start = y * 131 + left
        expected[start : start + 10] = bytes(10)
    require(data == header + expected, f"Incorrect rectangle or uncleared pixels in {path}")
    return left


def check_frames(phase: Path) -> int:
    keys = phase.name == "on"
    top = 18 if keys else 12
    first = rectangle(phase / "stock-first.pgm", 12)
    second = rectangle(phase / "stock-second.pgm", top)
    third = rectangle(phase / "stock-third.pgm", top)
    require(first < second < third, f"Timer did not advance in {phase}")
    early = phase / "stock-early.pgm"
    if keys:
        # Before the normal timer exit, the bottom of the display should
        # already show the caller's stack. Ignore the Stock clock at the top.
        stack = (phase / "stock-checkpoint.pgm").read_bytes()[-32 * 131 :]
        require(0 in stack and early.read_bytes().endswith(stack), "ON did not exit early")
    else:
        require(third < rectangle(early, top), "Window stopped before the last timer ticks")
    return 4


if __name__ == "__main__":
    scenarios = {"timer": actions(False), "on": actions(True)}
    verify_example(__doc__, "WINTST", scenarios, 13000, check_frames)
