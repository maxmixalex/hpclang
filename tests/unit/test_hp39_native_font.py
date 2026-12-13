"""ROM table identity must be independent of agreement with rendered pixels."""

from __future__ import annotations

import contextlib
import io
import lzma
import unittest
from dataclasses import replace
from pathlib import Path
from typing import Any

from test_support import load_module

ROOT = Path(__file__).resolve().parents[2]
oracle = load_module(
    "hp39_font_oracle", ROOT / "tests/e2e/harness/verify-hp39-native-font.py", register=True
)


class NativeFontIdentityTests(unittest.TestCase):
    bases: Any
    nor: bytes

    @classmethod
    def setUpClass(cls) -> None:
        fixture = "tests/e2e/fixtures/hp39gplus/flash.bin.xz"
        data = (ROOT / fixture).read_bytes()
        if data.startswith(b"version https://git-lfs.github.com/spec/"):
            raise RuntimeError(
                f"Fetch the HP 39g+ font fixture with git lfs pull --include={fixture}"
            )
        cls.nor = lzma.decompress(data)
        cls.bases = oracle.BASES["hp39gplus"]

    def test_d155_matches_reviewed_ascii_and_editline(self) -> None:
        with contextlib.redirect_stdout(io.StringIO()):
            oracle.verify_ascii_anchors(self.nor, self.bases)
            oracle.verify_editline_fingerprint(self.nor, self.bases, "hp39gplus")

    def test_wrong_table_location_cannot_validate_itself(self) -> None:
        for field in ("main", "mini"):
            with self.subTest(font=field), self.assertRaises(ValueError):
                shifted = replace(self.bases, **{field: getattr(self.bases, field) + 1})
                oracle.verify_ascii_anchors(self.nor, shifted)
        shifted = replace(self.bases, editline=self.bases.editline + 1)
        with self.assertRaises(SystemExit):
            oracle.verify_editline_fingerprint(self.nor, shifted, "hp39gplus")


if __name__ == "__main__":
    unittest.main()
