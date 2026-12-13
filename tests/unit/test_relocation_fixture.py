"""Check both relocation probe libraries without a calculator image."""

import ctypes
import sys
import tempfile
import unittest
from pathlib import Path

from test_support import load_module

ROOT = Path(__file__).resolve().parents[2]
FIXTURE = load_module(
    "relocation_fixture", ROOT / "tests/e2e/code-relocation/relocation_fixture.py"
)


@unittest.skipUnless(
    sys.platform.startswith("linux"), "The offline probes use Linux shared libraries"
)
class RelocationFixtureTests(unittest.TestCase):
    def test_every_variant_builds_and_resolves_its_runtime_symbols(self) -> None:
        for origins in (False, True):
            with self.subTest(origins=origins), tempfile.TemporaryDirectory() as directory:
                output = Path(directory)
                FIXTURE.build_fixture(output, origins=origins)
                # A shared object can link successfully even when a runtime
                # dependency is missing. Load it as the probes do.
                library = ctypes.CDLL(str(output / "geometry.so"))
                self.assertTrue(library.bank_catalog_grow)
                self.assertEqual(hasattr(library, "bank_catalog_grow_origins"), origins)
