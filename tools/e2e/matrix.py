"""Expand versioned test registries into builds and GitHub Actions jobs."""

from __future__ import annotations

import json
import subprocess
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Any

from e2e.build import E2E, OBJECTS, ROOT, build
from e2e.runtime_plan import plan
from e2e.target_matrix import targets


@dataclass(frozen=True)
class Payload:
    mode: str
    artifact: str
    family: str
    model: str
    stock: bool


@dataclass
class Matrix:
    builds: list[Payload]
    outputs: dict[str, object]

    def write(self, path: Path | None) -> None:
        if path is None:
            print(json.dumps(asdict(self), indent=2))
            return
        with path.open("a", encoding="utf-8") as stream:
            for key, jobs in self.outputs.items():
                stream.write(f"{key}={json.dumps(jobs)}\n")

    def compile(self, atfe: Path, jobs: int) -> None:
        for payload in self.builds:
            build(
                payload.mode,
                ROOT / "build/e2e" / payload.artifact,
                atfe,
                payload.family,
                payload.model,
                jobs,
            )

    def stock_assets(self) -> None:
        for payload in self.builds:
            if payload.stock:
                subprocess.run(
                    [
                        "bash",
                        E2E / "harness/prepare-stock-assets.sh",
                        ROOT / "build/e2e" / payload.artifact,
                        ROOT / "build/assets" / payload.artifact,
                    ],
                    cwd=ROOT,
                    check=True,
                )


def object_matrix(suites: list[dict[str, Any]], profiles: Path) -> Matrix:
    if not isinstance(suites, list) or not suites:
        raise ValueError("Expected a nonempty list of object suites")
    jobs = {mode: targets(profiles, mode) for mode in ("direct", "stock")}
    families = sorted({target["family"] for target in jobs["stock"]})
    names: list[str] = []
    builds = []
    include: list[dict[str, str]] = []
    for suite in suites:
        if not isinstance(suite, dict) or set(suite) != {"name", "families", "modes"}:
            raise ValueError(f"Invalid object suite {suite!r}")
        name = suite["name"]
        if not isinstance(name, str) or name not in OBJECTS or name in names:
            raise ValueError(f"Unsupported or repeated object suite {name!r}")
        names.append(name)
        for key, allowed in (("families", families), ("modes", list(jobs))):
            values = suite[key]
            if (
                not isinstance(values, list)
                or not values
                or any(value not in allowed for value in values)
                or len(set(values)) != len(values)
            ):
                raise ValueError(f"Invalid {key} in {name}")
        for family in families:
            if family in suite["families"]:
                builds.append(
                    Payload(
                        name, f"{name}/{family}", family, "universal", "stock" in suite["modes"]
                    )
                )
        for mode in suite["modes"]:
            include.extend(
                {"suite": name, "mode": mode, **target}
                for target in jobs[mode]
                if target["family"] in suite["families"]
            )
    return Matrix(builds, {"suites": names, "matrix": {"include": include}})


def load_matrix(group: str) -> Matrix:
    profiles = E2E / "targets"
    if group == "objects":
        return object_matrix(json.loads((E2E / "object-suites.json").read_text()), profiles)
    if group != "runtime":
        raise ValueError(f"Unknown E2E matrix {group!r}")
    suites = json.loads((E2E / "runtime-suites.json").read_text())
    devices = [json.loads(path.read_text()) for path in sorted(profiles.glob("*.json"))]
    planned = plan(suites, devices)
    return Matrix(
        [Payload(**item) for item in planned["builds"]],
        {context: planned[context] for context in ("direct", "stock")},
    )
