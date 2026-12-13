"""Expand versioned test registries into builds and GitHub Actions jobs."""

from __future__ import annotations

import json
import os
import shutil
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


@dataclass(frozen=True)
class Client:
    """An ordinary SDK client used by the Stock tests on HP49g+ and HP50g."""

    project: str
    launchers: dict[str, str]

    def compile(self, atfe: Path, jobs: int) -> None:
        env = {**os.environ, "PATH": str(atfe / "bin") + os.pathsep + os.environ["PATH"]}
        for model in ("hp49gplus", "hp50g"):
            output = ROOT / "build/e2e-clients" / self.project / model
            subprocess.run(
                [
                    "cmake",
                    "-S",
                    ROOT / self.project,
                    "-B",
                    output,
                    "-DCMAKE_BUILD_TYPE=MinSizeRel",
                    f"-DCMAKE_TOOLCHAIN_FILE={ROOT / 'cmake/toolchains/hpclang-armv4t.cmake'}",
                    f"-Dhpclang_DIR={ROOT / 'cmake'}",
                    f"-DHPCLANG_BUILD_MODEL={model}",
                ],
                env=env,
                check=True,
            )
            subprocess.run(
                ["cmake", "--build", output, "--parallel", str(jobs)], env=env, check=True
            )
            for target, artifact in self.launchers.items():
                launchers = ROOT / "build/e2e" / artifact / "launchers"
                launchers.mkdir(exist_ok=True, parents=True)
                shutil.copy(output / (target + "-launchers") / (model + ".hp"), launchers)


RUNTIME_CLIENTS = (
    Client(
        "examples/port1-install",
        {f"port1_{name}": f"port1-{name}" for name in ("install", "native", "remove")},
    ),
    Client("tests/e2e/port-library/startup", {"library_startup": "library-startup"}),
    Client("examples/declarative-ui", {"declarative_ui": "manager"}),
    Client("examples/declarative-ui-cpp", {"declarative_ui_cpp": "counter"}),
    Client("examples/hpgcc-window", {"hpgcc_window": "window-example"}),
)


@dataclass
class Matrix:
    builds: list[Payload]
    outputs: dict[str, object]
    clients: tuple[Client, ...] = ()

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

        for client in self.clients:
            client.compile(atfe, jobs)

    def asset_inputs(self, suite: str | None = None) -> dict[str, str]:
        """Group object assets by suite and runtime assets by build artifact."""
        selected: dict[str, str] = {}
        for payload in self.builds:
            if not payload.stock or (suite is not None and suite != payload.mode):
                continue
            # Only the HP39 launchers are put into Aplets. The HP48/49/50
            # library files are identical for every payload in the same suite.
            key = payload.mode if payload.mode in OBJECTS else payload.artifact
            if key not in selected or payload.family == "hp39":
                selected[key] = payload.artifact
        if not selected:
            raise ValueError(f"No Stock assets for suite {suite!r}")
        return selected

    def stock_assets(self, suite: str | None = None) -> None:
        for destination, artifact in self.asset_inputs(suite).items():
            source = ROOT / "build/e2e" / artifact
            if not (source / "launchers").is_dir():
                raise ValueError(f"Build or download {artifact} before preparing Stock assets")
            subprocess.run(
                [
                    "bash",
                    E2E / "harness/prepare-stock-assets.sh",
                    source,
                    ROOT / "build/assets" / destination,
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
        RUNTIME_CLIENTS,
    )
