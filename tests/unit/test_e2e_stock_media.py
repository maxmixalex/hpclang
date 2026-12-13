"""Media evidence rejects unsafe paths and detects content corruption."""

from __future__ import annotations

import json
import tempfile
import unittest
from collections.abc import Mapping
from pathlib import Path
from typing import Any, cast
from unittest.mock import patch

from test_support import load_module

ROOT = Path(__file__).resolve().parents[2]
MODULE = load_module("stock_media", ROOT / "tools/e2e/stock_media.py")


class MediaTests(unittest.TestCase):
    def read(self, data: dict[str, Any]) -> dict[str, Any]:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "media.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            return cast(dict[str, Any], MODULE.manifest(path))

    def test_fixture_declares_utf8_output_and_existing_sentinel(self) -> None:
        data = MODULE.manifest(ROOT / "tests/e2e/notebook-export/stock-media.json")
        self.assertIn("αβ", data["expected_files"]["HPCNOTE.TXT"])
        self.assertIn("KEEP.TXT", data["initial_files"])

    def test_invalid_schema_and_paths(self) -> None:
        base = {"version": 1, "initial_files": {}, "expected_files": {"OUT.TXT": "text"}}
        change: Mapping[str, object]
        for change in (
            {"version": True},
            {"version": 2},
            {"extra": 0},
            {"initial_files": []},
            {"expected_files": {}},
            {"expected_files": {"OUT.TXT": 123}},
            {"expected_files": {"OUT.TXT": "x" * 4097}},
            {"expected_files": {"../OUT": "bad"}},
            {"initial_files": {"bad\nname": "bad"}},
        ):
            with self.subTest(change=change), self.assertRaises(ValueError):
                self.read({**base, **change})

    def test_oracle_checks_retained_and_exported_bytes(self) -> None:
        data = {"initial_files": {"KEEP.TXT": "keep"}, "expected_files": {"OUT.TXT": "α\n"}}
        with patch.object(MODULE.subprocess, "check_output", side_effect=[b"keep", "α\n".encode()]):
            MODULE.verify(data, Path("card.img"))
        for contents in ([b"damaged", b"unused"], [b"keep", b"wrong"]):
            with patch.object(MODULE.subprocess, "check_output", side_effect=contents):
                with self.assertRaises(ValueError):
                    MODULE.verify(data, Path("card.img"))
