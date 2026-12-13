"""Preview or discard reproducible outputs of the project checks."""

from __future__ import annotations

import shutil
import subprocess
from collections.abc import Iterable
from pathlib import Path

CACHE = ("CACHEDIR.TAG", b"Signature: 8a477f597d28d172789f06886806bc55")
# Keep installs, release archives, emulator state and downloaded inputs separate.
OUTPUTS = {
    ".mypy_cache": CACHE,
    ".ruff_cache": CACHE,
    "site": ("index.html", b'name="generator" content="zensical-'),
    "build/unit": ("CMakeCache.txt", b"CMAKE_PROJECT_NAME:STATIC=hpclang_unit_tests\n"),
    "build/sdk": ("CMakeCache.txt", b"CMAKE_PROJECT_NAME:STATIC=hpclang\n"),
    "build/analysis-arm": ("launchers/compile_commands.json", b"stage1.c"),
}


def inspect_output(path: Path, marker: tuple[str, bytes] | None) -> int:
    """Return apparent bytes only for a self-contained generated directory."""
    if path.is_symlink() or path.resolve() != path or not path.is_dir():
        raise ValueError("indirect or invalid path")
    if (path / "share/hpclang").is_dir():
        raise ValueError("contains an installed SDK")
    size = 0
    for directory, folders, files in path.walk():
        if directory.is_mount() or directory.is_junction() or ".git" in folders:
            raise ValueError("nested mount or repository")
        if marker is None and (folders or any(not name.endswith(".pyc") for name in files)):
            raise ValueError("unexpected files in bytecode cache")
        for name in files:
            item = directory / name
            if name == ".git" or item.is_symlink() or not item.is_file():
                raise ValueError("unexpected link or special file")
            size += item.stat().st_size
    if marker is not None:
        filename, signature = marker
        source = path / filename
        if not source.is_file() or signature not in source.read_bytes().replace(b"\r\n", b"\n"):
            raise ValueError(f"missing generator signature in {filename}")
    return size


def protected_outputs(root: Path, candidates: Iterable[Path]) -> set[Path]:
    """Locate output directories containing tracked or non-ignored files."""
    protected = subprocess.check_output(
        [
            "git",
            "--literal-pathspecs",
            "ls-files",
            "--cached",
            "--others",
            "--exclude-standard",
            "-z",
            "--",
            *candidates,
        ],
        cwd=root,
    )
    return {
        parent for name in protected.decode().split("\0") if name for parent in Path(name).parents
    }


def clean(root: Path, sources: list[str], *, apply: bool) -> None:
    """Only consider ignored output locations inside this checkout."""
    candidates: dict[Path, tuple[str, bytes] | None] = {
        Path(name): marker for name, marker in OUTPUTS.items()
    }
    for name in sources:
        if name.endswith(".py"):
            candidates[Path(name).parent / "__pycache__"] = None
    keep = protected_outputs(root, candidates)
    total = 0
    verb = "Removed" if apply else "Would remove"
    for relative, marker in sorted(candidates.items()):
        path = root / relative
        if not path.exists():
            continue
        try:
            if not path.is_relative_to(root) or relative in keep:
                raise ValueError("outside checkout or contains tracked or non-ignored files")
            size = inspect_output(path, marker)
        except ValueError as error:
            print(f"Keeping {relative} ({error})")
            continue
        if apply:
            shutil.rmtree(path)
        print(f"{verb} {relative} ({size / 2**20:.2f} MiB)")
        total += size
    print(f"{verb} {total / 2**20:.2f} MiB in total")
    if not apply and total:
        print("Use clean --apply to remove the listed directories.")
