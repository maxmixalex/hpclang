import hashlib
import json
import os
import shutil
import subprocess
import tempfile
import unittest
import zipfile
from pathlib import Path

from test_support import load_module

ROOT = Path(__file__).resolve().parents[2]
PACK = load_module("sdk_package", ROOT / "tools/package-sdk.py")


class SdkPackageTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.prefix = self.root / "first prefix"
        self.sdk = self.prefix / "share/hpclang"
        for name in ("LICENSE", "cmake/hpclangConfig.cmake", "include/hpclang/abi.h"):
            path = self.sdk / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes((name + "\n").encode())
        (self.sdk / "example.sh").write_bytes(b"#!/bin/sh\nexit 0\n")
        self.output = self.root / "sdk.zip"

    def test_install_skips_development_directories_and_cache_files(self) -> None:
        # Run the repository install rules without copying the font catalog or
        # any of the developer's build directories into this fixture.
        checkout = self.root / "checkout"
        for folder in (
            "include/hpclang",
            "runtime/fonts",
            "platform",
            "cmake/profiles",
            "cmake/toolchains",
            "third_party/fatfs",
            "third_party/tinf",
            "examples/hello",
        ):
            (checkout / folder).mkdir(parents=True, exist_ok=True)
        for pattern in (
            "CMakeLists.txt",
            "LICENSE",
            "cmake/*.cmake",
            "tools/*.py",
            "tests/e2e/independent-*/*",
            "docs/sdk/*.md",
            "docs/sdk/screens/*.png",
            "docs/development/licensing.md",
        ):
            for source in ROOT.glob(pattern):
                if source.is_file() and source.suffix in {
                    "",
                    ".cmake",
                    ".txt",
                    ".md",
                    ".png",
                    ".c",
                    ".h",
                    ".py",
                    ".S",
                    ".ld",
                }:
                    dest = checkout / source.relative_to(ROOT)
                    dest.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copyfile(source, dest)
        (checkout / "runtime/fonts/fonts.zip").write_bytes(b"PK")
        (checkout / "include/hpclang/abi.h").touch()
        (checkout / "examples/hello/main.c").touch()
        ignored = (
            "runtime/.cache/data",
            "platform/.ruff_cache/input",
            "cmake/profiles/.mypy_cache/db",
            "examples/.venv/pyvenv.cfg",
            "examples/hello/build/output.elf",
            "examples/hello/CMakeCache.txt",
            "examples/hello/CMakeFiles/index",
            "examples/__pycache__/prepare-port1.pyc",
            "examples/temporary.pyc",
            "include/dist/old.h",
            "third_party/tinf/site/index.html",
        )
        for name in ignored:
            file = checkout / name
            file.parent.mkdir(parents=True, exist_ok=True)
            file.touch()
        build = self.root / "installer"
        prefix = self.root / "clean prefix"
        subprocess.run(
            ["cmake", "-S", checkout, "-B", build], check=True, stdout=subprocess.DEVNULL
        )
        subprocess.run(
            ["cmake", "--install", build, "--prefix", prefix], check=True, stdout=subprocess.DEVNULL
        )
        installed = prefix / "share/hpclang"
        self.assertTrue((installed / "examples/hello/main.c").is_file())
        self.assertTrue((installed / "runtime/fonts/fonts.zip").is_file())
        for name in ignored:
            self.assertFalse((installed / name).exists(), name)
        PACK.package(prefix, self.output)
        with zipfile.ZipFile(self.output) as archive:
            self.assertIn("share/hpclang/examples/hello/main.c", archive.namelist())
            for name in ("checklist-mark.png", "checklist-reverse.png"):
                self.assertEqual(
                    archive.read("share/hpclang/docs/screens/" + name),
                    (ROOT / "docs/sdk/screens" / name).read_bytes(),
                )
            for name in ignored:
                self.assertNotIn("share/hpclang/" + name, archive.namelist())

    def test_reproducible_after_copy_timestamp_and_mode_changes(self) -> None:
        first = PACK.package(self.prefix, self.output)
        other = self.root / "different prefix"
        shutil.copytree(self.prefix, other)
        for path in other.rglob("*"):
            if path.is_file():
                os.utime(path, (1700000000, 1700000000))
                path.chmod(0o600)
        second = self.root / "other.zip"
        self.assertEqual(PACK.package(other, second), first)
        self.assertEqual(second.read_bytes(), self.output.read_bytes())
        with zipfile.ZipFile(second) as archive:
            manifest = json.loads(archive.read(PACK.MANIFEST))
            self.assertEqual(set(manifest["files"]), set(archive.namelist()) - {PACK.MANIFEST})
            for name, entry in manifest["files"].items():
                data = archive.read(name)
                self.assertEqual(entry["size"], len(data))
                self.assertEqual(entry["sha256"], hashlib.sha256(data).hexdigest())
                self.assertEqual(archive.getinfo(name).external_attr >> 16 & 0o777, entry["mode"])
            archive.extractall(self.root / "unpacked")
        self.assertEqual((self.root / "unpacked/share/hpclang/LICENSE").read_bytes(), b"LICENSE\n")

    def test_missing_sdk_and_self_inclusion_reject(self) -> None:
        with self.assertRaises(ValueError):
            PACK.package(self.root / "missing", self.output)
        with self.assertRaises(ValueError):
            PACK.package(self.prefix, self.sdk / "recursive.zip")
        self.assertFalse(self.output.exists())

    def test_symlink_reject_preserves_previous_archive(self) -> None:
        PACK.package(self.prefix, self.output)
        before = self.output.read_bytes()
        try:
            (self.sdk / "external").symlink_to(self.root, target_is_directory=True)
        except OSError:
            self.skipTest("symbolic links unavailable")
        with self.assertRaises(ValueError):
            PACK.package(self.prefix, self.output)
        self.assertEqual(self.output.read_bytes(), before)


if __name__ == "__main__":
    unittest.main()
