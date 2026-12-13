"""Check the Python build orchestration without toolchains, firmware or hardware."""

from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

from e2e import build, direct
from e2e import matrix as suite_matrix
from e2e.matrix import load_matrix, object_matrix
from e2e.target_matrix import targets


class ApplicationTests(unittest.TestCase):
    def test_core_and_split_suites(self) -> None:
        for mode, setting in (("runtime", "KEYBOARD"), ("storage", "STORAGE")):
            app = build.application(mode, "all", {})
            self.assertEqual(app.target, "hpclang_e2e")
            self.assertEqual(app.flags, (f"-DHPCLANG_E2E_{setting}=ON",))
        for mode, group in (("hpgcc-window", 1), ("hpgcc-window-dialogs", 2)):
            app = build.application(mode, "all", {})
            self.assertEqual(app.source, build.E2E / "hpgcc-window")
            self.assertEqual(app.elf, "hpclang-hpgcc-window-e2e.elf")
            self.assertEqual(app.flags, (f"-DHPCLANG_WINDOW_GROUP={group}",))
        env = {"HPCLANG_E2E_SOUND_EXIT": "exit"}
        for mode, setting in (
            ("system-services", "exit"),
            ("system-services-exit", "exit"),
            ("system-services-immediate", "_Exit"),
        ):
            app = build.application(mode, "all", env)
            self.assertEqual(app.source, build.E2E / "system-services")
            self.assertEqual(app.flags, (f"-DHPCLANG_E2E_SOUND_EXIT={setting}",))

    def test_all_registry_entries_have_builds_and_cover_only_their_family(self) -> None:
        for group in ("runtime", "objects"):
            matrix = load_matrix(group)
            self.assertTrue(matrix.builds)
            self.assertEqual(len(matrix.builds), len({item.artifact for item in matrix.builds}))
            for item in matrix.builds:
                with self.subTest(suite=item.mode):
                    app = build.application(item.mode, item.family, {})
                    self.assertTrue((app.source / "CMakeLists.txt").is_file())
                    if group == "objects":
                        self.assertEqual(app.flags, (f"-DHPCLANG_E2E_FAMILY={item.family}",))

    def test_bad_suite_or_model_fails_before_creating_output(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            output = Path(temp) / "uncreated"
            for name, model in (("../escape", "universal"), ("runtime", "hp50g")):
                with self.subTest(suite=name), self.assertRaises(ValueError):
                    build.build(name, output, ROOT, family="hp39", model=model)
                self.assertFalse(output.exists())

    def test_result_address_requires_startup_and_defined_globals(self) -> None:
        mark = "01230008 B hpclang_e2e_result\n"
        for kind in ("T", "W"):
            nm = mark + f"01220000 {kind} hpclang_start\n"
            self.assertEqual(build.result_address(nm, ""), "0x01230008")
        for symbols, table in (
            (mark, ""),
            (nm + mark, ""),
            ("0122000 T hpclang_start", ""),
            (nm, "1: 0000 0 FUNC GLOBAL DEFAULT UND missing"),
        ):
            with self.subTest(symbols=symbols, table=table), self.assertRaises(ValueError):
                build.result_address(symbols, table)

    def test_manual_profiles_are_kept_in_universal_outputs_only(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "manual.json").write_text(
                json.dumps({"family": "demo", "target": "manual", "automated_e2e": False})
            )
            self.assertEqual(targets(root, "build"), [{"family": "demo", "target": "manual"}])
            with self.assertRaises(ValueError):
                targets(root, "direct")


class DirectTests(unittest.TestCase):
    def setUp(self) -> None:
        temp = tempfile.TemporaryDirectory(prefix="direct with spaces ")
        self.addCleanup(temp.cleanup)
        self.app = Path(temp.name)
        (self.app / "launchers").mkdir()
        (self.app / "launchers/hp50g.bin").write_bytes(b"launcher")
        (self.app / "e2e.result-address").write_text("0x01230008")

    def test_ui_records_and_checks_the_stack_for_the_selected_target(self) -> None:
        with patch("subprocess.run") as run:
            bundle = self.app / "shared x50ng"
            direct.run("ui", "hp4950", "hp50g", self.app, bundle)
        harness, verify = run.call_args_list
        self.assertEqual(harness.args[0][-3:], ["direct", "hp4950", self.app.resolve()])
        self.assertIn("--", harness.args[0])
        self.assertEqual(harness.kwargs["env"]["HPCLANG_E2E_TARGET"], "hp50g")
        self.assertEqual(harness.kwargs["env"]["HPCLANG_X50NG_DIST"], str(bundle.resolve()))
        self.assertEqual(harness.kwargs["env"]["HPCLANG_E2E_REQUIRE_KEYBOARD"], "0")
        self.assertEqual(harness.kwargs["env"]["HPCLANG_E2E_CAPTURE_STACK_POINTER"], "1")
        self.assertEqual(
            verify.args[0][1:], ["tests/e2e/ui/verify.py", "direct", "hp4950", "--stack-pointer"]
        )
        for command in (harness, verify):
            self.assertTrue(command.kwargs["check"])
            self.assertEqual(command.kwargs["cwd"], ROOT)

    def test_runtime_clears_inherited_model_and_checks_keyboard(self) -> None:
        (self.app / "launchers/hp49gplus.bin").touch()
        with (
            patch.dict("os.environ", {"HPCLANG_E2E_TARGET": "hp39gs"}),
            patch("subprocess.run") as run,
        ):
            direct.run("runtime", "hp4950", "", self.app)
            run.assert_called_once()
            environment = run.call_args.kwargs["env"]
        self.assertEqual(environment["HPCLANG_E2E_TARGET"], "")
        self.assertEqual(environment["HPCLANG_E2E_REQUIRE_KEYBOARD"], "1")
        self.assertEqual(environment["HPCLANG_E2E_CAPTURE_STACK_POINTER"], "0")

    def test_bad_selection_or_missing_launchers_fail_before_emulation(self) -> None:
        with patch("subprocess.run") as run:
            for suite, model in [
                ("notebook", "hp50g"),
                ("unknown", "hp50g"),
                ("ui", "hp40gs"),
                ("ui", ""),
            ]:
                with self.subTest(suite=suite, model=model), self.assertRaises(ValueError):
                    direct.run(suite, "hp4950", model, self.app)
            run.assert_not_called()


class OutputTests(unittest.TestCase):
    def populate(self, out: Path) -> None:
        with build.output_directory(out) as folder:
            (folder / "e2e.hpc").write_bytes(b"HPC1example")
            (folder / "e2e.elf").write_bytes(b"example")
            (folder / "e2e.result-address").write_text("0x100")
            (folder / "e2e.stock-setup.json").write_text("{}")

    def test_failed_rebuild_restores_the_previous_application(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp) / "old app"
            self.populate(out)
            with (
                self.assertRaisesRegex(RuntimeError, "failed"),
                build.output_directory(out) as fresh,
            ):
                (fresh / "e2e.hpc").write_bytes(b"broken")
                raise RuntimeError("failed")
            self.assertEqual((out / "e2e.hpc").read_bytes(), b"HPC1example")
            with build.output_directory(out) as new:
                self.assertEqual(list(new.iterdir()), [new / "launchers"])
            self.assertFalse((out / "e2e.stock-setup.json").exists())

    def test_refuses_unrelated_contents_and_symlink_destinations(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            out = root / "app"
            self.populate(out)
            (out / "note.txt").write_text("keep")
            for path in (out, root, ROOT, ROOT / "build"):
                with (
                    self.subTest(path=path),
                    self.assertRaises(ValueError),
                    build.output_directory(path),
                ):
                    self.fail("unrelated data must be preserved")
            self.assertEqual((out / "note.txt").read_text(), "keep")
            if sys.platform != "win32":
                empty = root / "empty"
                empty.mkdir()
                alias = root / "alias"
                alias.symlink_to(empty, target_is_directory=True)
                with self.assertRaises(ValueError), build.output_directory(alias):
                    self.fail("symlink must not be followed")
                self.assertTrue(alias.is_symlink())
                self.assertEqual(list(empty.iterdir()), [])


class GalleryTests(unittest.TestCase):
    def test_defaults_and_invalid_shard_numbers(self) -> None:
        index = "HPCLANG_GALLERY_SHARD_INDEX"
        count = "HPCLANG_GALLERY_SHARD_COUNT"
        self.assertEqual(build.gallery_shards({}), (None, 20))
        self.assertEqual(build.gallery_shards({index: "0"}), (0, 1))
        self.assertEqual(build.gallery_shards({index: "2", count: "3"}), (2, 3))
        for bad in ({count: "0"}, {index: "2", count: "2"}, {index: "-1"}, {count: "many"}):
            with self.subTest(env=bad), self.assertRaises(ValueError):
                build.gallery_shards(bad)

    def test_gallery_bundles_launchers_and_keeps_the_largest_shard(self) -> None:
        plan = build.Build("font-gallery", ROOT, ("hp50g",))

        def payload(folder: Path, shard: tuple[int, int]) -> None:
            index, count = shard
            self.assertEqual(count, 3)
            (folder / "e2e.hpc").write_bytes(b"HPC1" + bytes([index]) * (1, 4, 2)[index])
            (folder / "e2e.elf").write_text(str(index))
            (folder / "e2e.result-address").write_text("0x01220000\n")
            (folder / "launchers/hp50g.bin").write_bytes(bytes([index]))

        with (
            tempfile.TemporaryDirectory() as temp,
            build.output_directory(Path(temp) / "bundle") as out,
            patch.object(build.Build, "payload", side_effect=payload),
        ):
            plan.gallery(out, 3)
            self.assertEqual((out / "e2e.elf").read_text(), "1")
            self.assertEqual(
                (out / "e2e.gallery-shards.txt").read_text().splitlines(),
                ["00 5 0x01220000", "01 8 0x01220000", "02 6 0x01220000"],
            )
            self.assertEqual(
                [p.read_bytes() for p in sorted((out / "launchers").glob("*.bin"))],
                [b"\x00", b"\x01", b"\x02"],
            )
            self.assertFalse(list(out.glob(".shard-*")))


class MatrixTests(unittest.TestCase):
    def test_object_matrix_rejects_unknown_names_and_duplicate_modes(self) -> None:
        suite = {"name": "object-mutation", "families": ["hp39"], "modes": ["stock"]}
        for invalid in (
            [],
            [suite, suite],
            [suite | {"name": "unknown"}],
            [suite | {"modes": ["stock", "stock"]}],
            [suite | {"families": ["unknown"]}],
        ):
            with self.subTest(suites=invalid), self.assertRaises(ValueError):
                object_matrix(invalid, build.E2E / "targets")

    def test_runtime_builds_supplemental_example_and_startup_launchers(self) -> None:
        runtime = load_matrix("runtime")
        self.assertEqual(load_matrix("objects").clients, ())
        expected = {
            "port1-install",
            "port1-native",
            "port1-remove",
            "library-startup",
            "manager",
            "counter",
            "window-example",
        }
        names = [name for client in runtime.clients for name in client.launchers.values()]
        self.assertCountEqual(names, expected)
        self.assertFalse(set(names) & {payload.artifact for payload in runtime.builds})
        for client in runtime.clients:
            self.assertTrue((ROOT / client.project / "CMakeLists.txt").is_file())

        with (
            tempfile.TemporaryDirectory() as temp,
            patch.object(suite_matrix, "ROOT", Path(temp)),
            patch("e2e.matrix.subprocess.run") as run,
            patch("e2e.matrix.shutil.copy") as copy,
        ):
            for client in runtime.clients:
                client.compile(Path(temp) / "toolchain", 3)
            self.assertEqual(run.call_count, 2 * 2 * len(runtime.clients))
            self.assertCountEqual(
                [
                    c.args[1].relative_to(Path(temp)).as_posix() + "/" + c.args[0].name
                    for c in copy.call_args_list
                ],
                [
                    f"build/e2e/{name}/launchers/{model}.hp"
                    for name in expected
                    for model in ("hp49gplus", "hp50g")
                ],
            )

    def test_stock_assets_use_hp39_for_each_object_suite_and_distinct_runtime_payloads(
        self,
    ) -> None:
        objects = load_matrix("objects")
        self.assertEqual(
            objects.asset_inputs(),
            {
                name: f"{name}/hp39"
                for name in ("object-mutation", "object-catalog", "object-composite")
            },
        )
        self.assertEqual(
            objects.asset_inputs("object-catalog"), {"object-catalog": "object-catalog/hp39"}
        )
        runtime = load_matrix("runtime")
        self.assertEqual(
            runtime.asset_inputs(),
            {payload.artifact: payload.artifact for payload in runtime.builds if payload.stock},
        )
        self.assertEqual(len(runtime.asset_inputs("notebook")), 6)
        with self.assertRaisesRegex(ValueError, "No Stock assets"):
            objects.asset_inputs("../../unknown")

    def test_missing_stock_build_is_reported_before_preparing_assets(self) -> None:
        plan = load_matrix("objects")
        with (
            tempfile.TemporaryDirectory() as temp,
            patch.object(suite_matrix, "ROOT", Path(temp)),
            patch("e2e.matrix.subprocess.run") as run,
        ):
            with self.assertRaisesRegex(ValueError, "Build or download"):
                plan.stock_assets("object-catalog")
            run.assert_not_called()

    def test_github_outputs_keep_the_previewed_coverage(self) -> None:
        for name, keys in (("runtime", {"direct", "stock"}), ("objects", {"suites", "matrix"})):
            with self.subTest(group=name), tempfile.TemporaryDirectory() as temp:
                output = Path(temp) / "output"
                matrix = load_matrix(name)
                matrix.write(output)
                data = {
                    key: json.loads(value)
                    for key, value in (
                        line.split("=", 1) for line in output.read_text().splitlines()
                    )
                }
                self.assertEqual(set(data), keys)
                self.assertEqual(data, matrix.outputs)
