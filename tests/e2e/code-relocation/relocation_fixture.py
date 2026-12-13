"""Build the shared host fixture used by the Stock relocation probes."""

from __future__ import annotations

import ctypes as c
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
CORE = ROOT / "runtime/core"
STAGE = ROOT / "platform/armtoolbox/stage-stack.c"
SHIM = HERE / "threaded-return.c"
CORE_SOURCES = (
    "rpl-mutation.c",
    "rpl-reference.c",
    "rpl-backup.c",
    "rpl-port.c",
    "rpl-code.c",
    "rpl-object-store.c",
    "rpl-stack-view.c",
    "object-snapshot.c",
    "rpl-object-span.c",
)


class Origins(c.Structure):
    """Mirror hpclang_rpl_code_origins, including each register's modular offset."""

    _fields_ = [
        ("registers", (c.c_uint32 * 16) * 13),
        ("adjustment", c.c_uint32 * 13),
    ]


def fixture_sources(*, origins: bool = False) -> list[Path]:
    # origin-repair.c includes threaded-return.c to access its private helpers.
    shim = HERE / "origin-repair.c" if origins else SHIM
    return [STAGE, shim, *(CORE / name for name in CORE_SOURCES)]


def build_fixture(output: Path, cc: str = "cc", *, origins: bool = False) -> None:
    """Link the same runtime sources and ABI for every probe."""
    subprocess.run(
        [
            cc,
            "-shared",
            "-fPIC",
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            f"-DHPCLANG_TEST_ORIGINS_BYTES={c.sizeof(Origins)}",
            "-I" + str(CORE),
            "-I" + str(STAGE.parent),
            "-I" + str(ROOT / "include"),
            *fixture_sources(origins=origins),
            "-o",
            output / "geometry.so",
        ],
        check=True,
    )
