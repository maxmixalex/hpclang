"""Build the four independent Port 2 fixtures used by the Stock tests."""

import os
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PROJECT = Path("tests/e2e/port-recovery")
DEFAULT_SLOT = "0x160105"


def variants(slot: str = DEFAULT_SLOT) -> dict[str, tuple[str, ...]]:
    """Set every CMake cache option explicitly when switching configurations."""
    if not re.fullmatch(r"0[xX][0-9a-fA-F]+|[0-9]+", slot):
        raise ValueError("Expected an integer journal slot")
    return {
        mode: (
            "-DHPCLANG_RECOVERY_STOP_BEFORE_IDENTITY=" + ("ON" if mode == "interrupted" else "OFF"),
            "-DHPCLANG_RECOVERY_RETIRE_JOURNAL="
            + ("ON" if mode in {"retirement", "configuration"} else "OFF"),
            "-DHPCLANG_RECOVERY_RESTART_AFTER_REPAIR="
            + ("ON" if mode == "configuration" else "OFF"),
            "-DHPCLANG_RECOVERY_BOUND_JOURNAL_SLOT=" + (slot if mode == "configuration" else ""),
        )
        for mode in ("normal", "interrupted", "retirement", "configuration")
    }


def build(atfe: Path, jobs: int, slot: str) -> None:
    env = {**os.environ, "PATH": str(atfe / "bin") + os.pathsep + os.environ["PATH"]}
    for name, options in variants(slot).items():
        output = ROOT / "build/port-recovery" / name
        subprocess.run(
            [
                "cmake",
                "-S",
                ROOT / PROJECT,
                "-B",
                output,
                f"-DCMAKE_TOOLCHAIN_FILE={ROOT / 'cmake/toolchains/hpclang-armv4t.cmake'}",
                "-DCMAKE_BUILD_TYPE=MinSizeRel",
                *options,
            ],
            cwd=ROOT,
            env=env,
            check=True,
        )
        subprocess.run(
            ["cmake", "--build", output, "--parallel", str(jobs)],
            cwd=ROOT,
            env=env,
            check=True,
        )
