from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
import unittest
from collections.abc import Mapping
from pathlib import Path
from typing import Any
from unittest import mock

from test_support import load_module

ROOT = Path(__file__).resolve().parents[2]
lifecycle = load_module("stock_lifecycle", ROOT / "tests/e2e/harness/stock-lifecycle.py")


class StockLifecycleTests(unittest.TestCase):
    def test_relaunch_checkpoints_do_not_overwrite_initial_or_prior_launch(self) -> None:
        for family in ("hp39", "hp48", "hp4950"):
            with self.subTest(family=family), tempfile.TemporaryDirectory() as directory:
                root = Path(directory)
                sequences = root / "tests/e2e/sequences"
                sequences.mkdir(parents=True)
                (sequences / "reload.seq").write_text("")
                build = root / "build"
                build.mkdir()
                initial = build / "initial.json"
                good = {
                    "status": "pass",
                    "saw_pass": True,
                    "returned": True,
                    "return_settled": True,
                }
                initial.write_text(json.dumps(good | {"object_store_phase": 0x4F530300}))
                checkpoint = build / "model-frame-memory-1.json"
                checkpoint.write_text("initial measurement")
                contract = root / "contract.json"
                contract.write_text(
                    json.dumps(
                        {
                            "version": 1,
                            "family": family,
                            "initial_phase": "0x4f530300",
                            "relaunches": [
                                {"sequence": "reload.seq", "phase": f"0x4f53030{i}"} for i in (1, 2)
                            ],
                        }
                    )
                )
                observed: list[Path] = []

                def launch(
                    command: list[str],
                    *,
                    env: dict[str, str],
                    good: dict[str, Any] = good,
                    observed: list[Path] = observed,
                    **kwargs: object,
                ) -> None:
                    # Match the observer's exclusive creation: a reused prefix
                    # must fail rather than silently replace an earlier report.
                    path = Path(env["HPCLANG_E2E_FRAME_PREFIX"] + "-memory-1.json")
                    with path.open("x") as output:
                        output.write("new measurement")
                    observed.append(path)
                    Path(env["HPCLANG_X50NG_E2E_JSON"]).write_text(
                        json.dumps(good | {"object_store_phase": 0x4F530300 + len(observed)})
                    )

                env = {
                    "HPCLANG_E2E_FAMILY": family,
                    "TARGET": "model",
                    "HPCLANG_X50NG_E2E_JSON": str(initial),
                    "HPCLANG_E2E_FRAME_PREFIX": str(build / "model-frame"),
                }
                dist = build / "x50ng/dist"
                if family != "hp39":
                    dist = root / "shared bundle"
                    env["HPCLANG_X50NG_DIST"] = str(dist)
                with (
                    mock.patch.dict(os.environ, env, clear=True),
                    mock.patch.object(
                        lifecycle, "__file__", str(root / "tests/e2e/harness/stock-lifecycle.py")
                    ),
                    mock.patch.object(sys, "argv", ["stock-lifecycle.py", str(contract)]),
                    mock.patch.object(lifecycle.subprocess, "run", side_effect=launch) as emulator,
                ):
                    lifecycle.main()
                style = "style-50g.css" if family == "hp4950" else "style-40g.css"
                for invocation in emulator.call_args_list:
                    command = invocation.args[0]
                    self.assertEqual(command[0], str(dist / "x50ng"))
                    self.assertIn(f"--style={dist / style}", command)
                self.assertEqual(checkpoint.read_text(), "initial measurement")
                self.assertEqual(
                    observed,
                    [build / f"model-lifecycle-{index}-frame-memory-1.json" for index in (2, 3)],
                )

    def test_transport_selection_rejects_malformed_contracts(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "e2e.stock-lifecycle.json"
            path.write_text(
                (ROOT / "tests/e2e/object-composite/stock-lifecycle.json").read_text(),
                encoding="utf-8",
            )
            env = dict(
                os.environ,
                ROOT=str(ROOT),
                APP_DIR=directory,
                HPCLANG_E2E_FAMILY="hp48",
                HPCLANG_STOCK_REQUIRE_OBJECT_PHASE="1",
                PATH=str(Path(sys.executable).parent) + os.pathsep + os.environ["PATH"],
            )
            command = [
                "bash",
                "-c",
                # Normalize checkout line endings before passing shell source to Bash.
                # Keep the real environment, parser and fail-fast shell behavior.
                "set -eu\n"
                + (ROOT / "tests/e2e/harness/stock-lifecycle-env.sh").read_text(encoding="utf-8")
                + "\n"
                'test -z "$LIFECYCLE"; test -z "${HPCLANG_STOCK_REQUIRE_OBJECT_PHASE:-}"',
            ]
            result = subprocess.run(command, env=env, capture_output=True, text=True, check=False)
            self.assertEqual(result.returncode, 0, result.stderr)
            path.write_text('{"version":2,"families":{}}', encoding="utf-8")
            result = subprocess.run(command, env=env, capture_output=True, text=True, check=False)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("requires at least one family", result.stderr)

    def test_family_profiles_preserve_hp39_and_add_classic_relaunches(self) -> None:
        profiles = lifecycle.load_contract(
            ROOT / "tests/e2e/object-mutation/stock-lifecycle.json",
            ROOT / "tests/e2e/sequences",
        )
        self.assertEqual(set(profiles), {"hp39", "hp48", "hp4950"})
        self.assertEqual(len(profiles["hp39"]["relaunches"]), 14)
        for family in ("hp48", "hp4950"):
            self.assertEqual(profiles[family]["initial_phase"], "0x4f530400")
            self.assertEqual(
                [step["phase"] for step in profiles[family]["relaunches"]],
                ["0x4f530401", "0x4f530402"],
            )

    def test_invalid_family_profiles_are_rejected(self) -> None:
        good = json.loads((ROOT / "tests/e2e/object-mutation/stock-lifecycle.json").read_text())
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "contract.json"
            families: object
            for families in ({}, [], {"unknown": good["families"]["hp39"]}, {"hp48": {}}):
                with self.subTest(families=families), self.assertRaises(ValueError):
                    path.write_text(json.dumps(good | {"families": families}), encoding="utf-8")
                    lifecycle.load_contract(path, ROOT / "tests/e2e/sequences")

    def test_repository_contract(self) -> None:
        for contract in (ROOT / "tests/e2e").glob("*/stock-lifecycle.json"):
            with self.subTest(contract=contract):
                lifecycle.load_contract(contract, ROOT / "tests/e2e/sequences")

    def test_stale_phase_and_unsettled_pass_are_rejected(self) -> None:
        good = {
            "status": "pass",
            "saw_pass": True,
            "returned": True,
            "return_settled": True,
            "object_store_phase": 0x4F530301,
        }
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "result.json"
            path.write_text(json.dumps(good), encoding="utf-8")
            lifecycle.verify_result(path, "0x4f530301")
            change: Mapping[str, object]
            for change in (
                {"object_store_phase": 0x4F530300},
                {"return_settled": False},
                {"returned": False},
                {"saw_pass": False},
                {"status": "timeout"},
            ):
                with self.subTest(change=change), self.assertRaises(ValueError):
                    path.write_text(json.dumps(good | change), encoding="utf-8")
                    lifecycle.verify_result(path, "0x4f530301")

    def test_contract_cannot_escape_sequences_or_silently_ignore_fields(self) -> None:
        good = json.loads((ROOT / "tests/e2e/object-composite/stock-lifecycle.json").read_text())
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "contract.json"
            change: Mapping[str, object]
            for change in (
                {"version": True},
                {"extra": 1},
                {"relaunches": []},
                {"initial_phase": "0x50415353"},
                {"relaunches": [{"sequence": "../escape.seq", "phase": "0x4f530301"}]},
            ):
                with self.subTest(change=change), self.assertRaises(ValueError):
                    path.write_text(json.dumps(good | change), encoding="utf-8")
                    lifecycle.load_contract(path, ROOT / "tests/e2e/sequences")


if __name__ == "__main__":
    unittest.main()
