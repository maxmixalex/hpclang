"""Runtime planning preserves coverage while separating Stock-only fixtures."""

import json
import unittest
from collections.abc import Mapping
from pathlib import Path

from test_support import load_module

ROOT = Path(__file__).resolve().parents[2]
MODULE = load_module("runtime_plan", ROOT / "tools/e2e/runtime_plan.py")
PROFILES = [json.loads(path.read_text()) for path in (ROOT / "tests/e2e/targets").glob("*.json")]


class RuntimePlanTests(unittest.TestCase):
    def test_planned_verifiers_exist(self) -> None:
        suites = json.loads((ROOT / "tests/e2e/runtime-suites.json").read_text())
        result = MODULE.plan(suites, PROFILES)
        verifiers = {
            job["suite"]["verifier"] for kind in ("stock", "direct") for job in result[kind]
        }
        for script in verifiers - {""}:
            with self.subTest(script=script):
                self.assertTrue((ROOT / script).is_file(), script)

    def test_window_split_preserves_all_model_and_context_coverage(self) -> None:
        suites = json.loads((ROOT / "tests/e2e/runtime-suites.json").read_text())
        names = {"hpgcc-window", "hpgcc-window-dialogs"}
        selected = [suite for suite in suites if suite["mode"] in names]
        self.assertEqual({suite["mode"] for suite in selected}, names)
        result = MODULE.plan(selected, PROFILES)
        self.assertEqual(len(result["builds"]), 2)
        for name in names:
            direct = [job for job in result["direct"] if job["suite"]["mode"] == name]
            stock = [job for job in result["stock"] if job["suite"]["mode"] == name]
            self.assertEqual({job["family"] for job in direct}, {"hp39", "hp48", "hp4950"})
            self.assertEqual(
                {job["model"]["target"] for job in stock},
                {profile["target"] for profile in PROFILES},
            )
            self.assertTrue(all(job["suite"]["verifier"] for job in direct + stock))

    def test_existing_universal_coverage(self) -> None:
        result = MODULE.plan([{"mode": "runtime", "keyboard": True}], PROFILES)
        self.assertEqual(len(result["builds"]), 1)
        self.assertEqual(len(result["direct"]), 3)
        self.assertEqual(len(result["stock"]), 6)
        self.assertEqual({job["model"]["target"] for job in result["direct"]}, {""})

    def test_stock_only_model_payloads(self) -> None:
        result = MODULE.plan(
            [{"mode": "notebook", "keyboard": False, "contexts": ["stock"], "build": "model"}],
            PROFILES,
        )
        self.assertEqual(result["direct"], [])
        self.assertEqual(len(result["builds"]), 6)
        self.assertEqual(len(result["stock"]), 6)
        for job in result["stock"]:
            self.assertEqual(job["suite"]["artifact"], f"notebook-{job['model']['target']}")
        self.assertTrue(all(build["stock"] for build in result["builds"]))

    def test_port_fixture_only_selects_supported_families(self) -> None:
        suites = json.loads((ROOT / "tests/e2e/runtime-suites.json").read_text())
        result = MODULE.plan([s for s in suites if s["mode"] == "notebook-backup"], PROFILES)
        self.assertEqual(result["direct"], [])
        models = {"hp48gii", "hp49gplus", "hp50g"}
        self.assertEqual({job["model"]["target"] for job in result["stock"]}, models)
        self.assertEqual(len(result["builds"]), len(models))
        for job in result["stock"]:
            self.assertEqual(job["suite"]["artifact"], f"notebook-backup-{job['model']['target']}")

    def test_direct_model_builds_do_not_expand_to_other_calculators(self) -> None:
        result = MODULE.plan(
            [{"mode": "probe", "keyboard": False, "contexts": ["direct"], "build": "model"}],
            PROFILES,
        )
        self.assertEqual(len(result["direct"]), 6)
        self.assertTrue(all(job["model"]["target"] for job in result["direct"]))
        self.assertFalse(any(build["stock"] for build in result["builds"]))

    def test_invalid_schema_fails_before_building(self) -> None:
        base = {"mode": "runtime", "keyboard": True}
        change: Mapping[str, object]
        for change in (
            {"extra": True},
            {"keyboard": 1},
            {"mode": "../bad"},
            {"contexts": []},
            {"contexts": ["stock", "stock"]},
            {"families": ["typo"]},
            {"build": "typo"},
            {"verifier": "../verify.py"},
            {"verifier": "tests/e2e/demo/verify_../escape.py"},
            {"verifier": "tests/e2e/demo/verify_.py"},
        ):
            with self.subTest(change=change), self.assertRaises(ValueError):
                MODULE.plan([{**base, **change}], PROFILES)
        with self.assertRaises(ValueError):
            MODULE.plan([base, base], PROFILES)

    def test_disabled_stock_target_is_not_scheduled(self) -> None:
        profiles = [{**p, "automated_stock_e2e": False} for p in PROFILES]
        with self.assertRaises(ValueError):
            MODULE.plan([{"mode": "probe", "keyboard": False}], profiles)

    def test_artifact_collisions_are_rejected(self) -> None:
        with self.assertRaises(ValueError):
            MODULE.plan(
                [
                    {"mode": "probe-hp39gplus", "keyboard": False},
                    {"mode": "probe", "keyboard": False, "build": "model"},
                ],
                PROFILES,
            )
