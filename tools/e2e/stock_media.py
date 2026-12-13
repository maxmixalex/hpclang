#!/usr/bin/env python3
"""Prepare and independently verify a fixture's raw 16 MiB FAT16 card."""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import tempfile
from pathlib import Path
from typing import NotRequired, TypedDict, cast


class Media(TypedDict):
    version: int
    initial_files: dict[str, str]
    expected_files: dict[str, str]
    free_clusters: NotRequired[int]


def manifest(path: Path) -> Media:
    data = json.loads(path.read_text(encoding="utf-8"))
    required = {"version", "initial_files", "expected_files"}
    if not isinstance(data, dict) or set(data) - {"free_clusters"} != required:
        raise ValueError("Expected version, initial_files and expected_files")
    if type(data["version"]) is not int or data["version"] != 1:
        raise ValueError("Unsupported media manifest version")
    for field in ("initial_files", "expected_files"):
        if not isinstance(data[field], dict):
            raise ValueError(f"{field} must map FAT 8.3 filenames to UTF-8 text")  # noqa: TRY004 - malformed JSON manifests have one public error type
        for name, text in data[field].items():
            if not re.fullmatch(r"[A-Z0-9_]{1,8}(?:\.[A-Z0-9_]{1,3})?", name):
                raise ValueError(f"Invalid fixture filename: {name}")
            if not isinstance(text, str) or len(text.encode("utf-8")) > 4096:
                raise ValueError(f"Invalid fixture text: {name}")
    if not data["expected_files"]:
        raise ValueError("Media witness must declare an expected output")
    if "free_clusters" in data:
        count = data["free_clusters"]
        if type(count) is not int or count < 0:
            raise ValueError("free_clusters must be a nonnegative integer")
        if "FILLER.BIN" in data["initial_files"] or "FILLER.BIN" in data["expected_files"]:
            raise ValueError("FILLER.BIN is reserved when limiting free space")
    return cast(Media, data)


def prepare(data: Media, image: Path) -> None:
    with image.open("wb") as output:
        output.truncate(16 * 1024 * 1024)
    subprocess.run(["mkfs.fat", "-F", "16", str(image)], check=True, capture_output=True)
    for name, text in data["initial_files"].items():
        subprocess.run(
            ["mcopy", "-i", str(image), "-", f"::/{name}"],
            input=text.encode("utf-8"),
            check=True,
            capture_output=True,
        )

    if "free_clusters" in data:
        with image.open("rb") as boot:
            boot.seek(11)
            cluster_bytes = int.from_bytes(boot.read(2), "little") * boot.read(1)[0]
        listing = subprocess.check_output(
            ["mdir", "-i", str(image), "::/"], env={**os.environ, "LC_ALL": "C"}, text=True
        )
        free = re.search(r"([0-9][0-9 ]*) bytes free", listing)
        if not free:
            raise ValueError("Cannot determine free space on fixture card")
        fill = int(free[1].replace(" ", "")) - data["free_clusters"] * cluster_bytes
        if fill < 0:
            raise ValueError("Requested free space exceeds fixture capacity")
        with tempfile.TemporaryDirectory() as directory:
            filler = Path(directory) / "filler"
            with filler.open("wb") as output:
                output.truncate(fill)
            subprocess.run(["mcopy", "-i", str(image), str(filler), "::/FILLER.BIN"], check=True)


def verify(data: Media, image: Path) -> None:
    for name, text in (data["initial_files"] | data["expected_files"]).items():
        actual = subprocess.check_output(["mtype", "-i", str(image), f"::/{name}"])
        if actual != text.encode("utf-8"):
            raise ValueError(f"{name}: raw-card content differs from fixture expectation")
    print("PASS: raw FAT card output and retained fixture files")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("operation", choices=("prepare", "verify"))
    parser.add_argument("manifest", type=Path)
    parser.add_argument("image", type=Path)
    args = parser.parse_args()
    data = manifest(args.manifest)
    (prepare if args.operation == "prepare" else verify)(data, args.image)


if __name__ == "__main__":
    main()
