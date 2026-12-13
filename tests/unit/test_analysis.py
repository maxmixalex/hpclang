from __future__ import annotations

import json
import os
import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest
from collections.abc import Sequence
from pathlib import Path
from typing import cast
from unittest.mock import patch

compile_key = runpy.run_path(str(Path(__file__).resolve().parents[2] / "tools/analyze.py"))[
    "compile_key"
]


class AnalysisCommands(unittest.TestCase):
    def test_tidy_discovers_target_headers_and_caches_each_language(self) -> None:
        tool = runpy.run_path(str(Path(__file__).resolve().parents[2] / "tools/analyze.py"))
        include = tool["tidy_includes"]
        with tempfile.TemporaryDirectory(prefix="target headers ") as folder:
            root = Path(folder)
            cxx = root / "c++"
            cxx.mkdir()
            flags = ["--target=arm-none-eabi", "-march=armv4t", "-mthumb", "--sysroot=" + folder]
            args = ["clang", "-Werror", *flags, "-DTEST", "-c", "client.cpp"]
            start = "#include <...> search starts here:\n"
            end = "End of search list.\n"
            with patch("subprocess.run") as run:
                run.return_value.stderr = f"{start} {cxx}\n {root}\n{end}"
                expected = ["-nostdinc", "-isystem", str(cxx), "-isystem", str(root)]
                self.assertEqual(include(args, ".cpp"), expected)
                self.assertEqual(include([*args, "-O2"], ".cpp"), expected)
                run.assert_called_once_with(
                    ["clang", *flags, "-E", "-x", "c++", "-v", "-"],
                    input="",
                    capture_output=True,
                    text=True,
                    check=True,
                )
                run.return_value.stderr = f"{start} {root}\n{end}"
                self.assertEqual(include(args, ".c"), ["-nostdinc", "-isystem", str(root)])
                self.assertEqual(run.call_count, 2)
                self.assertEqual(run.call_args.args[0][-3], "c")

    def test_tidy_rejects_missing_or_incomplete_target_headers(self) -> None:
        tool = runpy.run_path(str(Path(__file__).resolve().parents[2] / "tools/analyze.py"))
        with patch("subprocess.run") as run:
            for listing in ("", " .\n", "End of search list.\n", " missing\nEnd of search list.\n"):
                run.return_value.stderr = "#include <...> search starts here:\n" + listing
                with self.assertRaisesRegex(RuntimeError, "Could not read c include paths"):
                    tool["tidy_includes"](["clang"], ".c")

    def test_move_contract_exception_is_limited_to_timer_fixtures(self) -> None:
        arguments = runpy.run_path(str(Path(__file__).resolve().parents[2] / "tools/analyze.py"))[
            "contract_test_analyzer_args"
        ]
        for source in (
            "tests/unit/test_timer_cpp.cpp",
            "tests/e2e/system-services/timer.cpp",
        ):
            self.assertEqual(
                arguments(source),
                [
                    "--extra-arg=-Xanalyzer",
                    "--extra-arg=-analyzer-disable-checker=cplusplus.Move",
                ],
            )
        for source in (
            "include/hpclang/timer.hpp",
            "runtime/core/timer.c",
            "examples/timer-cpp/main.cpp",
            "tests/unit/other.cpp",
            "examples/test_timer_cpp.cpp",
        ):
            self.assertEqual(arguments(source), [], source)

    def key(
        self, extra: Sequence[str] = (), directory: str = "/build/a", output: str = "first.o"
    ) -> tuple[tuple[str, ...], str | None]:
        return cast(
            tuple[tuple[str, ...], str | None],
            compile_key(
                [
                    "/tools/clang",
                    "-I/sdk/include",
                    "--target=arm-none-eabi",
                    "-march=armv4t",
                    "-ffunction-sections",
                    *extra,
                    "-o",
                    output,
                    "-c",
                    "/sdk/runtime.c",
                ],
                Path(directory),
            ),
        )

    def test_same_configuration_in_different_targets(self) -> None:
        self.assertEqual(self.key(), self.key(directory="/build/b", output="second.o"))

    def test_definitions_and_architectures_remain_distinct(self) -> None:
        self.assertNotEqual(self.key(["-DMODEL=1"]), self.key(["-DMODEL=2"]))
        self.assertNotEqual(self.key(), self.key(["--target=x86_64-linux-gnu"]))

    def test_relative_include_paths_keep_their_context(self) -> None:
        for option in ("-I", "-isystem", "-iquote", "-include", "-imacros"):
            with self.subTest(option=option):
                self.assertNotEqual(
                    self.key([option, "generated"]),
                    self.key([option, "generated"], directory="/build/b"),
                )
        self.assertNotEqual(self.key(["-Igenerated"]), self.key(["-Igenerated"], directory="/b"))

    def test_absolute_include_spelling_is_preserved(self) -> None:
        self.assertNotEqual(self.key(["-I/sdk/alias"]), self.key(["-I/sdk/real"]))

    def test_unknown_options_and_response_files_keep_context(self) -> None:
        for option in (
            "@options",
            "-fmodule-map-file=module.map",
            "-new-compiler-option",
        ):
            with self.subTest(option=option):
                self.assertNotEqual(self.key([option]), self.key([option], directory="/build/b"))


@unittest.skipUnless(os.name == "posix" and shutil.which("git"), "POSIX analysis runner")
class AnalysisRunner(unittest.TestCase):
    def test_second_configuration_failure_and_duplicate_elimination(self) -> None:
        for tracked in (True, False):
            with self.subTest(tracked=tracked):
                self.second_configuration_case(tracked)

    def test_project_coverage_rejects_a_production_or_example_source_missing_from_the_database(
        self,
    ) -> None:
        check = runpy.run_path(str(Path(__file__).resolve().parents[2] / "tools/analyze.py"))[
            "check_coverage"
        ]
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            required = {
                "runtime/bootstrap/start.c",
                "platform/example/launcher.cc",
                "examples/demo/main.cpp",
            }
            files = required | {
                "runtime/fonts/generated/t.c",
                "tests/external.c",
                "third_party/dependency.c",
                "runtime/core/ignore.h",
            }
            for name in files:
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.touch()
            check(root, files | {"runtime/deleted.c"}, required)
            for missing in required:
                with self.subTest(source=missing), self.assertRaisesRegex(SystemExit, missing):
                    check(root, files, required - {missing})

    def test_ignored_sources_are_excluded_but_unstaged_sources_are_owned(self) -> None:
        owned_sources = runpy.run_path(
            str(Path(__file__).resolve().parents[2] / "tools/analyze.py")
        )["owned_sources"]
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            (root / ".gitignore").write_text("ignored/\n")
            (root / "tracked.c").write_text("int tracked;\n")
            subprocess.run(["git", "-C", str(root), "add", "tracked.c"], check=True)
            (root / "new source.c").write_text("int added;\n")
            (root / "ignored").mkdir()
            (root / "ignored/private.c").write_text("int ignored;\n")
            self.assertEqual(owned_sources(root), {".gitignore", "tracked.c", "new source.c"})

    def second_configuration_case(self, tracked: bool) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "tools").mkdir()
            script = root / "tools/analyze.py"
            shutil.copyfile(Path(__file__).resolve().parents[2] / "tools/analyze.py", script)
            source = root / "sample.c"
            source.write_text("int sample(void) { return 0; }\n")
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            if tracked:
                subprocess.run(["git", "-C", str(root), "add", "sample.c"], check=True)
            checker = root / "check"
            checker.write_text(
                f"#!{sys.executable}\n"
                "import json, pathlib, sys\n"
                "db=pathlib.Path(sys.argv[sys.argv.index('-p')+1])/'compile_commands.json'\n"
                "entries=json.loads(db.read_text())\n"
                "assert len(entries)==2, entries\n"
                "sys.exit(any('-DBROKEN=1' in e['arguments'] for e in entries))\n"
            )
            checker.chmod(0o755)
            command = [sys.executable, str(script), str(checker)]
            for index, broken in enumerate((0, 0, 1)):
                build = root / f"build{index}"
                build.mkdir()
                entry = {
                    "directory": str(build),
                    "file": str(source),
                    "arguments": [
                        "/tools/clang",
                        f"-DBROKEN={broken}",
                        "-c",
                        str(source),
                        "-o",
                        f"output{index}.o",
                    ],
                }
                (build / "compile_commands.json").write_text(json.dumps([entry]))
                command.extend(("--arm-build", str(build)))
            result = subprocess.run(command, capture_output=True, text=True, check=False)
            self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
            self.assertIn("3 compile entries, 2 unique configurations", result.stdout)
            self.assertIn("1/1 sources completed", result.stdout)


if __name__ == "__main__":
    unittest.main()
