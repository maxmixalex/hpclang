"""Compatibility tools read individual source files without extracting a tree."""

import io
import tarfile
import tempfile
import unittest
import zipfile
from pathlib import Path

from test_support import load_module

ROOT = Path(__file__).resolve().parents[2]
REFERENCE = load_module("reference_archive", ROOT / "tests/compat/reference_archive.py")


class ReferenceArchiveTests(unittest.TestCase):
    def test_reads_zip_and_tar_members_and_rejects_directories(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            payload = b"int main(void) { return 0; }\n"
            with zipfile.ZipFile(root / "sources.ZIP", "w") as archive:
                archive.writestr("src/", b"")
                archive.writestr("src/app.c", payload)
            with tarfile.open(root / "sources.tar.gz", "w:gz") as tar:
                folder = tarfile.TarInfo("src/")
                folder.type = tarfile.DIRTYPE
                tar.addfile(folder)
                source = tarfile.TarInfo("src/app.c")
                source.size = len(payload)
                tar.addfile(source, io.BytesIO(payload))
            for path in root.iterdir():
                with self.subTest(path=path.name), REFERENCE.open_reference(path) as read:
                    self.assertEqual(read("src/app.c"), payload)
                    with self.assertRaises(KeyError):
                        read("missing.c")
                    with self.assertRaisesRegex(ValueError, "not a file"):
                        read("src/")
            self.assertFalse((root / "src").exists())
