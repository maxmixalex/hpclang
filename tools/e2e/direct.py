"""Run one Direct job with the runtime matrix's keyboard, stack and display checks."""

from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

from e2e.build import E2E, ROOT
from e2e.runtime_plan import load_plan
from e2e.target_matrix import targets


def run(
    suite: str, family: str, model: str, application: Path | None, dist: Path | None = None
) -> None:
    jobs = [
        job
        for job in load_plan()["direct"]
        if job["family"] == family
        and job["suite"]["mode"] == suite
        and job["model"]["target"] in ("", model)
    ]
    if len(jobs) != 1:
        raise ValueError(f"No matching Direct job for {suite} on {model or family}")
    spec = jobs[0]["suite"]
    profiles = targets(E2E / "targets", "direct", family, model or None)
    app = application.resolve() if application else ROOT / "build" / ("e2e-" + suite)
    inputs = [
        app / "e2e.result-address",
        *(app / "launchers" / (p["target"] + ".bin") for p in profiles),
    ]
    for path in inputs:
        if not path.is_file():
            raise ValueError(f"Missing {path}. Build the {suite} suite or use --input.")

    capture = suite == "ui"
    env = {
        **os.environ,
        "HPCLANG_E2E_TARGET": model,
        "HPCLANG_E2E_REQUIRE_KEYBOARD": "1" if spec["keyboard"] else "0",
        "HPCLANG_E2E_CAPTURE_STACK_POINTER": "1" if capture else "0",
    }
    if dist is not None:
        env["HPCLANG_X50NG_DIST"] = str(dist.resolve())
    harness = E2E / "harness"
    subprocess.run(
        [
            "bash",
            harness / "setup-runtime.sh",
            "direct",
            family,
            "--",
            "bash",
            harness / "run-family.sh",
            "direct",
            family,
            app,
        ],
        env=env,
        cwd=ROOT,
        check=True,
    )
    if spec["verifier"]:
        command = [sys.executable, spec["verifier"], "direct", family]
        if capture:
            command.append("--stack-pointer")
        subprocess.run(command, env=env, cwd=ROOT, check=True)
