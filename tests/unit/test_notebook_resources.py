"""Reject incomplete or exhausted Notebook ARM resource observations."""

import json
import runpy
import struct
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
VERIFY = runpy.run_path(str(ROOT / "tests/e2e/notebook-entry/verify_notebook_entry.py"))[
    "verify_resources"
]


class NotebookResourcesTests(unittest.TestCase):
    def test_independent_image_fits_selected_rw_mapping(self) -> None:
        builder = runpy.run_path(str(ROOT / "tests/e2e/independent-notebook/build_notebook.py"))
        for static, mapping in ((4320, 32768), (8192, 32768), (8193, 36864), (20480, 45056)):
            with self.subTest(static=static):
                self.assertEqual(builder["editor_rw_bytes"](static), mapping)
                self.assertEqual(
                    builder["editor_rw_bytes"](static, flash_recovery=True), mapping + 4096
                )
        for budget in (20480, builder["EDITOR_RW_BYTES"]):
            with self.subTest(budget=budget):
                static = budget - 8192 - 4096
                header = struct.pack("<4sIII", b"HPC1", 4, 0, static)
                self.assertEqual(builder["read_image"](header + b"code", budget)[0], b"code")
                header = struct.pack("<4sIII", b"HPC1", 4, 0, static + 1)
                with self.assertRaisesRegex(ValueError, str(budget)):
                    builder["read_image"](header + b"code", budget)

    def test_resource_bounds_and_required_observation(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "hp39gplus-frame-memory-1.json"
            with self.assertRaises(FileNotFoundError):
                VERIFY(root, "hp39gplus")
            words = [1, 32, 2048, 2112, 8192, 12000, 25000, 36864]
            path.write_text(json.dumps({"version": 1, "id": 1, "words": words}))
            self.assertEqual(VERIFY(root, "hp39gplus"), words)
            for index, value in [
                (0, 2),
                (1, 0),
                (2, 2200),
                (3, 8192),
                (4, 4096),
                (5, 25001),
                (5, 0),
                (6, 30000),
                (7, 36865),
                (1, True),
            ]:
                with self.subTest(index=index, value=value):
                    bad = words.copy()
                    bad[index] = value
                    path.write_text(json.dumps({"version": 1, "id": 1, "words": bad}))
                    with self.assertRaises(AssertionError):
                        VERIFY(root, "hp39gplus")


if __name__ == "__main__":
    unittest.main()
