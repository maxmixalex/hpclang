"""Exercise task selection and command lines using throwaway checkouts."""

from __future__ import annotations

import contextlib
import io
import json
import subprocess
import sys
import tempfile
import tomllib
import unittest
from pathlib import Path
from unittest.mock import call, patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

import project
from e2e import recovery


class ProjectTests(unittest.TestCase):
    def test_poe_tasks_match_direct_cli(self) -> None:
        config = tomllib.loads((ROOT / "pyproject.toml").read_text(encoding="utf-8"))
        tasks = config["tool"]["poe"]["tasks"]
        descriptions = project.task_descriptions()
        self.assertEqual(set(tasks), set(descriptions))
        self.assertTrue(
            {"check", "static-check", "cpp-check", "docs", "sdk", "package", "e2e"} <= set(tasks)
        )
        for name, entry in tasks.items():
            with self.subTest(name=name):
                self.assertEqual(entry["cmd"], f"python tools/project.py {name}")
                self.assertTrue(descriptions[name].strip())
                stdout = io.StringIO()
                with contextlib.redirect_stdout(stdout), self.assertRaisesRegex(SystemExit, "0"):
                    project.parse_args([name, "--help"])
                self.assertIn(descriptions[name], " ".join(stdout.getvalue().split()))

    def test_inventory_handles_partial_edits_new_files_and_ignored_outputs(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp).resolve()
            subprocess.run(["git", "init", "-q"], cwd=root, check=True)
            (root / ".gitignore").write_text("ignored/\n")
            names = [
                "owned/a.c",
                "owned/deleted.py",
                "owned/new file.py",
                "ignored/test.c",
                "third_party/sample.c",
                "runtime/fonts/generated/table.c",
                "build/new.c",
            ]
            for name in names:
                path = root / name
                path.parent.mkdir(exist_ok=True, parents=True)
                path.touch()
            subprocess.run(
                ["git", "add", "--", "owned/a.c", "owned/deleted.py", "third_party/sample.c"],
                cwd=root,
                check=True,
            )
            (root / "owned/deleted.py").unlink()
            if sys.platform != "win32":
                (root / "owned/link.c").symlink_to(root / "ignored/test.c")
            with patch.object(project, "ROOT", root):
                expected = ["owned/a.c", "owned/new file.py"]
                self.assertEqual(project.sources(), [".gitignore", *expected])
                self.assertEqual(
                    project.sources([str(root / "owned"), str(root / "owned/a.c")]), expected
                )
                for path in (root.parent, root / "ignored", root / "third_party", root / "missing"):
                    with self.subTest(path=path), self.assertRaises(ValueError):
                        project.sources([str(path)])

    def test_check_mode_never_rewrites_sources(self) -> None:
        files = ["front end.cpp", "main.h", "worker.py", "example.md", "run.sh"]
        with patch.object(project, "run") as run:
            project.format_files(files, check=True, native=True, python=True)
            self.assertEqual(
                run.call_args_list,
                [
                    call("clang-format", "--dry-run", "--Werror", "--", "front end.cpp", "main.h"),
                    call("ruff", "format", "--check", "--", "worker.py", "example.md"),
                ],
            )
        with patch.object(project, "run") as run:
            project.lint(files)
            self.assertEqual(
                run.call_args_list,
                [
                    call("ruff", "check", "--no-cache", "--", "worker.py"),
                    call("shellcheck", "-S", "warning", "--", "run.sh"),
                ],
            )

    def test_docs_alone_checks_python_snippets_before_rendering(self) -> None:
        with (
            patch.object(project, "sources", return_value=["example.md", "worker.py", "main.c"]),
            patch.object(project, "run") as run,
        ):
            self.assertEqual(project.main(["docs"]), 0)
            self.assertEqual(
                run.call_args_list[0], call("ruff", "format", "--check", "--", "example.md")
            )
            self.assertIn(call("zensical", "build", "--clean", "--strict"), run.call_args_list)

    def test_batches_preserve_order_and_limit_command_length(self) -> None:
        names = [f"path with space/{i:05}.c" for i in range(1600)]
        batches = list(project.batches(iter(names)))
        self.assertGreater(len(batches), 1)
        self.assertEqual([n for batch in batches for n in batch], names)
        for group in batches:
            self.assertLessEqual(len(subprocess.list2cmdline(group)), 12000)

    def test_launcher_database_has_real_arm_arguments_and_omits_vendor_code(self) -> None:
        with tempfile.TemporaryDirectory() as temp, patch.object(project, "BUILD", Path(temp)):
            db = project.launcher_database(Path(temp) / "cross compiler")
            entries = json.loads((db / "compile_commands.json").read_text())
            files = {Path(entry["file"]).relative_to(ROOT).as_posix() for entry in entries}
            self.assertIn("platform/armtoolbox/stage1.c", files)
            self.assertIn("runtime/bootstrap/run.c", files)
            self.assertTrue(
                all(name.endswith(".c") and not name.startswith("third_party/") for name in files)
            )
            for entry in entries:
                args = entry["arguments"]
                self.assertEqual(args[0], str(Path(temp) / "cross compiler/bin/clang"))
                self.assertIn("--target=arm-none-eabi", args)
                self.assertIn("-mthumb", args)
                self.assertIn("-ffreestanding", args)
                self.assertEqual(args[args.index("-c") + 1], entry["file"])

    def test_analysis_uses_nested_clients_and_distinct_builds_for_optional_sources(self) -> None:
        names = [
            "tests/unit/CMakeLists.txt",
            "tests/e2e/CMakeLists.txt",
            "tests/e2e/port-recovery/application/CMakeLists.txt",
            "tests/e2e/port-recovery/CMakeLists.txt",
            "examples/hello/CMakeLists.txt",
            "tests/font-cmake/CMakeLists.txt",
            "tests/e2e/harness/build.sh",
        ]
        with patch.object(project, "sources", return_value=names):
            plans = list(project.arm_projects())
        self.assertIn(
            (Path("tests/e2e/port-recovery/application"), "", ("-DHPCLANG_BUILD_MODEL=hp50g",)),
            plans,
        )
        self.assertIn((Path("examples/hello"), "", ()), plans)
        self.assertIn((Path("tests/font-cmake"), "", ()), plans)
        self.assertEqual(
            [flags for source, _, flags in plans if source == recovery.PROJECT],
            list(recovery.variants().values()),
        )
        self.assertNotIn(Path("tests/unit"), {p for p, _, _ in plans})
        self.assertEqual(len(plans), len({str(p) + suffix for p, suffix, _ in plans}))
        settings = {option for _, _, options in plans for option in options}
        self.assertTrue(
            {
                "-DHPCLANG_E2E_STORAGE=ON",
                "-DHPCLANG_E2E_KEYBOARD=ON",
                "-DHPCLANG_E2E_SOUND_EXIT=exit",
                "-DHPCLANG_E2E_SOUND_EXIT=_Exit",
            }
            <= settings
        )

    def test_recovery_modes_match_their_stock_scenarios(self) -> None:
        options = recovery.variants("0x123456")
        self.assertEqual(list(options), ["normal", "interrupted", "retirement", "configuration"])
        self.assertEqual(
            [tuple(item.split("=")[1] for item in settings) for settings in options.values()],
            [
                ("OFF", "OFF", "OFF", ""),
                ("ON", "OFF", "OFF", ""),
                ("OFF", "ON", "OFF", ""),
                ("OFF", "ON", "ON", "0x123456"),
            ],
        )
        with patch.object(subprocess, "run") as run:
            for address in ("", "0x", "23;1"):
                with self.subTest(address=address), self.assertRaises(ValueError):
                    recovery.build(ROOT, 2, address)
            run.assert_not_called()

    def test_analysis_builds_recovery_headers_before_using_generated_database(self) -> None:
        plans = [
            (Path("examples/hello"), "", ()),
            (project.RECOVERY_CLIENT, "", ("-DHPCLANG_BUILD_MODEL=hp50g",)),
        ]
        with (
            patch.object(project, "arm_projects", return_value=plans),
            patch.object(project, "toolchain", return_value=ROOT / "arm"),
            patch.object(project, "launcher_database", return_value=ROOT / "launchers"),
            patch.object(project, "run") as run,
        ):
            db = project.databases(3)
            configurations = [
                op for op in run.call_args_list if "-S" in op.args and "env" in op.kwargs
            ]
            self.assertEqual(len(configurations), len(plans))
            for op in configurations:
                self.assertEqual(op.kwargs["env"]["hpclang_DIR"], str(ROOT / "cmake"))
                self.assertFalse(
                    any(
                        str(arg).startswith(("-DHPCLANG_ROOT=", "-Dhpclang_DIR="))
                        for arg in op.args
                    )
                )
            builds = [op.args for op in run.call_args_list if "--build" in op.args]
            expected = project.BUILD / "analysis-arm" / project.RECOVERY_CLIENT
            self.assertEqual(
                builds,
                [("cmake", "--build", expected, "--target", "analysis_headers", "--parallel", "3")],
            )
            self.assertEqual(db[-2:], ["--arm-build", str(expected)])
            self.assertEqual(run.call_args_list[-1].args, builds[0])

    def test_type_check_includes_scripts_across_directories(self) -> None:
        with patch.object(project, "run") as run:
            scripts = ["one/run.py", "one/verify_entry.py", "two/verify_pool.py"]
            project.type_check([*scripts, "two/app.c"])
            run.assert_called_once_with(
                sys.executable, "-m", "mypy", "--config-file", "pyproject.toml", *scripts
            )

    def test_failing_tool_status_reaches_the_caller(self) -> None:
        with patch.object(
            project, "dispatch", side_effect=subprocess.CalledProcessError(7, ["ruff"])
        ):
            self.assertEqual(project.main(["static-check"]), 7)
        with (
            patch.object(project, "dispatch", side_effect=FileNotFoundError("missing command")),
            contextlib.redirect_stderr(io.StringIO()) as stderr,
        ):
            self.assertEqual(project.main(["static-check"]), 2)
            self.assertIn("missing command", stderr.getvalue())

    def test_check_reuses_host_configuration_and_runs_both_analyzers(self) -> None:
        with (
            patch.object(project, "sources", return_value=[]),
            patch.object(project, "toolchain", return_value=ROOT / "arm"),
            patch.object(
                project, "databases", return_value=["--host-build", "host", "--arm-build", "arm"]
            ) as databases,
            patch.object(project, "configure_host") as configure,
            patch.object(project, "run") as run,
        ):
            self.assertEqual(project.main(["check", "--jobs", "3"]), 0)
            databases.assert_called_once_with(3)
            configure.assert_not_called()
            cpp = [c.args for c in run.call_args_list if "tools/analyze.py" in c.args]
            self.assertEqual(len(cpp), 2)
            self.assertIn("--tidy", cpp[0])
            self.assertIn(ROOT / "arm/bin/clang-check", cpp[1])
            for command in cpp:
                self.assertIn("--require-coverage", command)
                self.assertEqual(command[-4:], ("--host-build", "host", "--arm-build", "arm"))
            self.assertIn("ctest", [c.args[0] for c in run.call_args_list])

    def test_rejects_stock_filters_during_matrix_builds(self) -> None:
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaisesRegex(SystemExit, "2"):
            project.parse_args(["e2e-matrix", "runtime", "--build", "--suite", "notebook"])
        args = project.parse_args(
            ["e2e-matrix", "objects", "--stock-assets", "--suite", "object-catalog"]
        )
        self.assertEqual(args.suite, "object-catalog")

    def test_rejects_nonpositive_jobs_before_execution(self) -> None:
        with (
            patch.object(project, "dispatch") as dispatch,
            contextlib.redirect_stderr(io.StringIO()),
        ):
            with self.assertRaisesRegex(SystemExit, "2"):
                project.main(["cpp-test", "-j0"])
            dispatch.assert_not_called()

    def test_package_forwards_all_selected_paths(self) -> None:
        options = [
            "--output-archive",
            "--compare-source",
            "--aplet-assets",
            "--aplet-tool",
            "--independent-notebooks",
        ]
        args = [v for flag in options for v in (flag, "some directory/" + flag[2:])]
        with patch.object(project, "toolchain"), patch.object(project, "run") as run:
            self.assertEqual(project.main(["package", *args]), 0)
            run.assert_called_once_with(
                sys.executable,
                "tests/sdk/check.py",
                *[
                    v
                    for flag in options
                    for v in (flag, str((Path("some directory") / flag[2:]).resolve()))
                ],
            )

    def test_sdk_install_does_not_require_a_cross_compiler(self) -> None:
        dest = (Path.cwd() / "custom sdk").resolve()
        with patch.object(project, "toolchain") as toolchain, patch.object(project, "run") as run:
            self.assertEqual(project.main(["sdk", "--prefix", str(dest)]), 0)
            toolchain.assert_not_called()
            self.assertEqual(
                run.call_args_list[-1],
                call("cmake", "--install", project.BUILD / "sdk", "--prefix", dest),
            )
