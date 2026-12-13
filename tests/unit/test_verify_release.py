"""Check the release gate offline, without using Actions or downloading artifacts."""

from __future__ import annotations

import json
import unittest
from pathlib import Path
from typing import Any, cast
from unittest.mock import call, patch

from test_support import load_module

ROOT = Path(__file__).resolve().parents[2]
RELEASE = load_module("verify_release", ROOT / "tests/sdk/verify-release.py")


def passed(*steps: str) -> dict[str, Any]:
    return {
        "conclusion": "success",
        "steps": [{"name": step, "conclusion": "success"} for step in steps],
    }


class ReleaseTests(unittest.TestCase):
    def setUp(self) -> None:
        self.core = {"id": 1, "event": "push", "head_branch": "main", "head_sha": "a" * 40}
        self.runtime = dict(
            self.core,
            id=2,
            path=".github/workflows/e2e-runtime.yml",
            run_number=17,
            conclusion="success",
        )

    def companion(self, *runs: dict[str, Any]) -> dict[str, dict[str, Any]]:
        result = json.dumps({"workflow_runs": runs})
        with patch.object(RELEASE, "api", return_value=result):
            return cast(
                dict[str, dict[str, Any]],
                RELEASE.companion_jobs("owner/repo", self.core, "e2e-runtime.yml"),
            )

    def test_wrong_run_and_stale_success(self) -> None:
        for key, value in (
            ("event", "pull_request"),
            ("head_branch", "topic"),
            ("head_sha", "b" * 40),
            ("path", ".github/workflows/quality.yml"),
        ):
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, "no matching"):
                self.companion(dict(self.runtime, **{key: value}))
        for status in (None, "failure"):
            newer = dict(self.runtime, run_number=18, id=3, conclusion=status)
            with self.assertRaisesRegex(ValueError, "run 3 has not passed"):
                self.companion(self.runtime, newer)

    def test_jobs_must_match_the_run_and_include_later_pages(self) -> None:
        job = dict(passed(), head_sha=self.core["head_sha"])
        records = [dict(job, name=str(i)) for i in range(142)]
        batches = [json.dumps({"jobs": records[i : i + 50]}) for i in range(0, len(records), 50)]
        with patch.object(RELEASE, "api", side_effect=batches) as api:
            jobs = RELEASE.workflow_jobs("owner/repo", self.runtime)
            self.assertEqual(
                api.call_args_list,
                [
                    call("owner/repo", f"actions/runs/2/jobs?per_page=50&page={i}")
                    for i in (1, 2, 3)
                ],
            )
            self.assertEqual(list(jobs.values()), records)
            RELEASE.require_job(jobs, "141")
        wrong = json.dumps({"jobs": [dict(job, name="other", head_sha="c" * 40)]})
        with patch.object(RELEASE, "api", return_value=wrong):
            with self.assertRaisesRegex(ValueError, "different commit"):
                RELEASE.workflow_jobs("owner/repo", self.runtime)

    def test_port_matrix_requires_both_roms_and_the_stock_steps(self) -> None:
        objects = {f"Stock object-mutation / {model}": passed() for model in RELEASE.MODELS}
        core = {}
        runtime = {"Stock / port-library / hp48gii": passed()}
        for model in ("hp49gplus", "hp50g"):
            for suite in RELEASE.PORT_SUITES:
                core[f"Stock ports / {model} / {suite}"] = passed("Execute native port suite")
            runtime[f"Stock / port-library / {model}"] = passed(*RELEASE.RAM_STEPS)
            runtime[f"Stock / code-relocation / {model}"] = passed()
            for suffix in ("", "-backup", "-replace", "-remove"):
                runtime[f"Stock / port-flash{suffix} / {model}"] = passed()

        RELEASE.verify_native_ports(core, runtime, objects)
        for jobs in (core, runtime, objects):
            for name in list(jobs):
                job = jobs.pop(name)
                with self.subTest(missing=name), self.assertRaisesRegex(ValueError, name):
                    RELEASE.verify_native_ports(core, runtime, objects)
                jobs[name] = job
                for step in job["steps"]:
                    step["conclusion"] = "skipped"
                    with self.subTest(skipped=name), self.assertRaisesRegex(ValueError, name):
                        RELEASE.verify_native_ports(core, runtime, objects)
                    step["conclusion"] = "success"
