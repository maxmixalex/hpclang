"""The CI font comparison checks contents and sizes without rewriting the catalog."""

import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

from fonts import check


class FontAssetCheckTests(unittest.TestCase):
    def setUp(self) -> None:
        workspace = tempfile.TemporaryDirectory()
        self.addCleanup(workspace.cleanup)
        base = Path(workspace.name)
        self.committed = base / "committed"
        self.fresh = base / "fresh"
        for folder in (self.committed, self.fresh):
            (folder / "sample").mkdir(parents=True)
            (folder / "sample/bitmap.S").write_bytes(b"bits")
            (folder / "catalog.json").write_bytes(b"{}")

    def test_size_limits_are_inclusive(self) -> None:
        with patch.object(check, "MAX_FILE", 4), patch.object(check, "MAX_TOTAL", 6):
            check.check_assets(self.committed, self.fresh)
        with patch.object(check, "MAX_FILE", 3), self.assertRaisesRegex(ValueError, "bitmap.S"):
            check.check_assets(self.committed, self.fresh)
        with patch.object(check, "MAX_TOTAL", 5), self.assertRaisesRegex(ValueError, "300 MiB"):
            check.check_assets(self.committed, self.fresh)

    def test_same_size_change_and_stale_and_missing_files(self) -> None:
        (self.fresh / "sample/bitmap.S").write_bytes(b"bit2")
        (self.fresh / "catalog.json").unlink()
        (self.fresh / "index.cmake").write_bytes(b"new")
        with self.assertRaisesRegex(ValueError, "3 font files differ") as caught:
            check.check_assets(self.committed, self.fresh)
        for file in ("bitmap.S", "catalog.json", "index.cmake"):
            self.assertIn(file, str(caught.exception))
        self.assertEqual((self.committed / "sample/bitmap.S").read_bytes(), b"bits")
        self.assertTrue((self.committed / "catalog.json").is_file())

    def test_empty_output_fails(self) -> None:
        with self.assertRaisesRegex(ValueError, "no files"):
            check.check_assets(self.committed, self.fresh / "empty")
