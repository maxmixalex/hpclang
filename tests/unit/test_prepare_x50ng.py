"""Keep all x50ng entry points buildable under the repository's formatting rules."""

import argparse
import tempfile
import unittest
from pathlib import Path

from test_support import load_module

ROOT = Path(__file__).resolve().parents[2]
SOURCES = ROOT / "tests/e2e/harness/x50ng"
PREPARE = load_module("prepare_x50ng", ROOT / "tools/prepare-x50ng.py")


class EmulatorFrontendTests(unittest.TestCase):
    def test_install_all_checked_in_frontends_and_keep_the_selector(self) -> None:
        args = argparse.Namespace(
            direct_frontend=SOURCES / "e2e-main.c",
            stock_frontend=SOURCES / "stock-launcher-main.c",
            gallery_frontend=SOURCES / "gallery-main.c",
            selector=SOURCES / "main.c",
            headless_header=SOURCES / "headless-ui-init.h",
            stage_layout=ROOT / "platform/armtoolbox/stage-layout.h",
        )
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            src = root / "src"
            src.mkdir()
            makefile = root / "Makefile"
            makefile.write_text("SOURCES = ./src/main.c\n")
            PREPARE.patch_frontends(root, args)
            selector = (src / "main.c").read_bytes()
            self.assertEqual(selector, args.selector.read_bytes())
            for kind in ("direct", "stock", "gallery"):
                with self.subTest(frontend=kind):
                    file = f"hpclang_{kind}.c"
                    name = f"hpclang_{kind}_main"
                    code = (src / file).read_text()
                    self.assertEqual(makefile.read_text().count("src/" + file), 1)
                    self.assertIn(name.encode(), selector)
                    self.assertEqual(code.count(name), 1)
                    self.assertEqual(
                        code.replace(name, "main"), getattr(args, kind + "_frontend").read_text()
                    )

    def test_rename_just_the_definition(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "program.c"
            output = Path(directory) / "wrapped.c"
            prefix = "int main(int argc, char **argv);\n// int main(int argc, char **argv) {\n"
            for signature in (
                "int main(int argc, char **argv)",
                "int main(int argc,\n char** argv)",
            ):
                with self.subTest(signature=signature):
                    definition = signature + "\n{ return argc; }\n"
                    source.write_text(prefix + definition)
                    PREPARE.copy_frontend(source, output, "renamed")
                    self.assertEqual(
                        output.read_text(), prefix + definition.replace("main", "renamed")
                    )

    def test_missing_or_ambiguous_definition_keeps_existing_file(self) -> None:
        body = "int main(int argc, char **argv) { return 0; }\n"
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "program.c"
            output = Path(directory) / "wrapped.c"
            output.write_text("unchanged")
            for text in (
                "int main(void) { return 0; }",
                body * 2,
                "int main(int argc, char **argv);",
            ):
                with self.subTest(text=text):
                    source.write_text(text)
                    with self.assertRaisesRegex(SystemExit, "exactly one"):
                        PREPARE.copy_frontend(source, output, "renamed")
                    self.assertEqual(output.read_text(), "unchanged")
