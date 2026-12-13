"""Build independent copies of the entry fixture and compare release artifacts."""

from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any


def check(toolchain: Path, model: str = "hp50g", hp39_assets: Path | None = None) -> dict[str, Any]:
    source = Path(__file__).resolve().parent
    inputs = {name: source / name for name in ("build.py", "entry.S", "probe.c", "link.ld")}
    inputs["bootstrap-sync.S"] = source.parents[2] / "runtime/bootstrap/sync.S"
    outputs: tuple[str, ...] = (
        "program.HP",
        "probe.bin",
        "probe.elf",
        "metadata.json",
        "build.json",
    )
    bundle_files = {"HPGCC000.000", "HP39DIR.000", "HP39DIR.CUR", "HPCRESET.000"}
    if hp39_assets is not None:
        outputs += tuple("aplet/" + name for name in sorted(bundle_files))
    hashes = {name: hashlib.sha256(path.read_bytes()).hexdigest() for name, path in inputs.items()}
    with tempfile.TemporaryDirectory(prefix="hpclang-entry-build-") as temporary:
        root = Path(temporary)
        builds = []
        for name in ("first", "independent copy"):
            copy = root / name / "source"
            copy.mkdir(parents=True)
            for filename, path in inputs.items():
                shutil.copyfile(path, copy / filename)
            output = copy.parent / "output"
            subprocess.run(
                [
                    sys.executable,
                    str(copy / "build.py"),
                    "--toolchain",
                    str(toolchain),
                    "--model",
                    model,
                    "--bootstrap-sync",
                    str(copy / "bootstrap-sync.S"),
                    "--output",
                    str(output),
                ],
                check=True,
            )
            manifest = json.loads((output / "build.json").read_text())
            if manifest["inputs"] != hashes:
                raise ValueError("build input hashes differ from the maintained source")
            for artifact, digest in manifest["outputs"].items():
                if hashlib.sha256((output / artifact).read_bytes()).hexdigest() != digest:
                    raise ValueError(f"artifact hash mismatch: {artifact}")
            if hp39_assets is not None:
                bundle = output / "aplet"
                subprocess.run(
                    [
                        sys.executable,
                        str(source / "build-hp39-aplet.py"),
                        "--assets",
                        str(hp39_assets),
                        "--c-probe",
                        str(output / "probe.bin"),
                        "--output",
                        str(bundle),
                    ],
                    check=True,
                )
                if {item.name for item in bundle.iterdir()} != bundle_files:
                    raise ValueError("unexpected independent HP39 transfer set")
            builds.append(output)
        comparisons = {}
        for name in outputs:
            original = (builds[0] / name).read_bytes()
            if original != (builds[1] / name).read_bytes():
                raise ValueError(f"independent build differs: {name}")
            comparisons[name] = hashlib.sha256(original).hexdigest()
        for name, expected in hashes.items():
            if hashlib.sha256(inputs[name].read_bytes()).hexdigest() != expected:
                raise ValueError(f"source changed during check: {name}")
    return {
        "inputs": hashes,
        "identical_outputs": comparisons,
        "scope": "Build reproducibility only; no emulator or hardware execution.",
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--toolchain", type=Path, required=True)
    parser.add_argument("--model", choices=("hp48gii", "hp49gplus", "hp50g"), default="hp50g")
    parser.add_argument(
        "--hp39-assets", type=Path, help="also compare independent HP39 C Aplet bundles"
    )
    args = parser.parse_args()
    print(json.dumps(check(args.toolchain.resolve(), args.model, args.hp39_assets), indent=2))


if __name__ == "__main__":
    main()
