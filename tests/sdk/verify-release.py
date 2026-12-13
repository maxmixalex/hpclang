"""Check the SDK and six public Notebook downloads from a completed Core runtime run."""

from __future__ import annotations

import argparse
import hashlib
import io
import json
import re
import subprocess
import tempfile
import zipfile
from collections.abc import Iterator, Sequence
from pathlib import Path
from typing import Any

MODELS = ("hp39gplus", "hp39gs", "hp40gs", "hp48gii", "hp49gplus", "hp50g")
# GitHub timed out serving 100 jobs with step details after a Runtime rerun.
PAGE_SIZE = 50


def pages(repo: str, endpoint: str, key: str) -> Iterator[dict[str, Any]]:
    page = 1
    while True:
        batch = json.loads(api(repo, f"{endpoint}?per_page={PAGE_SIZE}&page={page}"))[key]
        yield from batch
        if len(batch) < PAGE_SIZE:
            return
        page += 1


def api(repo: str, endpoint: str) -> bytes:
    return subprocess.check_output(["gh", "api", f"repos/{repo}/{endpoint}"])


def workflow_jobs(repo: str, run: dict[str, Any]) -> dict[str, dict[str, Any]]:
    jobs = {}
    for job in pages(repo, f"actions/runs/{run['id']}/jobs", "jobs"):
        if job["head_sha"] != run["head_sha"]:
            raise ValueError(f"{job['name']}: job belongs to a different commit")
        jobs[job["name"]] = job
    return jobs


def companion_jobs(repo: str, core: dict[str, Any], workflow: str) -> dict[str, dict[str, Any]]:
    """Use the same branch, event and commit as Core, even for a PR build."""
    endpoint = f"actions/workflows/{workflow}/runs"
    query = f"head_sha={core['head_sha']}&event={core['event']}"
    runs = [
        run
        for run in json.loads(api(repo, f"{endpoint}?{query}"))["workflow_runs"]
        if run["path"] == f".github/workflows/{workflow}"
        and all(run[key] == core[key] for key in ("head_sha", "head_branch", "event"))
    ]
    if not runs:
        raise ValueError(f"no matching {workflow} run for Core run {core['id']}")
    run = max(runs, key=lambda item: item["run_number"])
    if run["conclusion"] != "success":
        raise ValueError(f"{workflow} run {run['id']} has not passed")
    print(f"Checking {workflow} run {run['id']}")
    return workflow_jobs(repo, run)


def require_job(jobs: dict[str, dict[str, Any]], name: str, steps: Sequence[str] = ()) -> None:
    job = jobs.get(name)
    if not job or job["conclusion"] != "success":
        raise ValueError(f"{name}: required job did not pass")
    for step in steps:
        if not any(s["name"] == step and s["conclusion"] == "success" for s in job["steps"]):
            raise ValueError(f"{name}: required step did not pass: {step}")


def verify_stock_notebook(jobs: dict[str, dict[str, Any]]) -> None:
    suites = {
        "notebook": MODELS,
        "notebook-entry": MODELS,
        "notebook-backup": ("hp48gii", "hp49gplus", "hp50g"),
        "notebook-export": ("hp49gplus", "hp50g"),
    }
    for suite, models in suites.items():
        for model in models:
            require_job(jobs, f"Stock / {suite} / {model}")
    print("Stock Notebook application regressions passed")


PORT_SUITES = (
    "recovery",
    "installation",
    "template",
    "creation",
    "reclamation",
    "backup-reclamation",
    "registration",
    "retirement",
    "publication",
    "application",
    "identity",
)
RAM_STEPS = (
    "Check Stock Port 1 installation, removal and conflict handling",
    "Check library initialization during Stock startup",
)


def verify_native_ports(
    core: dict[str, dict[str, Any]],
    runtime: dict[str, dict[str, Any]],
    objects: dict[str, dict[str, Any]],
) -> None:
    for model in MODELS:
        require_job(objects, f"Stock object-mutation / {model}")
    require_job(runtime, "Stock / port-library / hp48gii")
    for model in ("hp49gplus", "hp50g"):
        for suite in PORT_SUITES:
            require_job(core, f"Stock ports / {model} / {suite}", ("Execute native port suite",))
        require_job(runtime, f"Stock / port-library / {model}", RAM_STEPS)
        for suite in (
            "code-relocation",
            "port-flash",
            "port-flash-backup",
            "port-flash-replace",
            "port-flash-remove",
        ):
            require_job(runtime, f"Stock / {suite} / {model}")
    print("Stock Port 0/1/2 regressions passed on the supported models")


def download(repo: str, artifacts: list[dict[str, Any]], name: str) -> dict[str, bytes]:
    matches = [item for item in artifacts if item["name"] == name and not item["expired"]]
    if len(matches) != 1:
        raise ValueError(f"{name}: expected one available artifact, found {len(matches)}")
    item = matches[0]
    with tempfile.TemporaryFile() as output:
        subprocess.run(
            ["gh", "api", f"repos/{repo}/actions/artifacts/{item['id']}/zip"],
            stdout=output,
            check=True,
        )
        output.seek(0)
        if "sha256:" + hashlib.file_digest(output, "sha256").hexdigest() != item["digest"]:
            raise ValueError(f"{name}: downloaded archive differs from GitHub artifact digest")
        with zipfile.ZipFile(output) as archive:
            files = [info for info in archive.infolist() if not info.is_dir()]
            if len({info.filename for info in files}) != len(files):
                raise ValueError(f"{name}: duplicate ZIP member")
            return {info.filename: archive.read(info) for info in files}


def verify_transfers(model: str, files: dict[str, bytes], manifest: bytes, source: str) -> None:
    lines = manifest.decode("ascii").splitlines()
    for name, data in files.items():
        digest = hashlib.sha256(data).hexdigest()
        if f"{digest}  {name}" not in lines:
            raise ValueError(f"{model}/{name}: download differs from {source} manifest")
    if len(lines) != len(files):
        raise ValueError(f"{model}: unexpected entries in {source} manifest")


def verify(
    repo: str,
    run_id: int,
    commit: str,
    expected_sdk: str | None,
    *,
    final: bool = False,
    local_notebooks: Path | None = None,
    native_ports: bool = False,
) -> tuple[bytes, dict[str, dict[str, bytes]]]:
    if final and (not expected_sdk or local_notebooks is None):
        raise ValueError(
            "--final requires both --sdk-sha256 and --local-notebooks from the matching local build"
        )
    endpoint = f"actions/runs/{run_id}"
    run = json.loads(api(repo, endpoint))
    if (
        run["path"] != ".github/workflows/atfe-runtime.yml"
        or run["head_sha"] != commit
        or run["conclusion"] != "success"
    ):
        raise ValueError("expected a successful Core runtime run for the specified head commit")
    if final and (run["event"] != "push" or run["head_branch"] != "main"):
        raise ValueError("final qualification requires a push run on main")
    jobs = workflow_jobs(repo, run)
    if final or native_ports:
        runtime = companion_jobs(repo, run, "e2e-runtime.yml")
        verify_stock_notebook(runtime)
        if native_ports:
            objects = companion_jobs(repo, run, "e2e-object-mutation.yml")
            verify_native_ports(jobs, runtime, objects)
    for model in MODELS:
        name = (
            "HP48gII independent Stock entry and return"
            if model == "hp48gii"
            else f"{model} independent Notebook save and relaunch"
        )
        require_job(jobs, name)

    artifacts = list(pages(repo, endpoint + "/artifacts", "artifacts"))
    sdk = download(repo, artifacts, "verified-sdk")
    if set(sdk) != {"hpclang-sdk.zip"}:
        raise ValueError("expected the SDK artifact to contain hpclang-sdk.zip")
    digest = hashlib.sha256(sdk["hpclang-sdk.zip"]).hexdigest()
    if expected_sdk and digest != expected_sdk:
        raise ValueError("downloaded SDK differs from the expected local release archive")
    print(f"{run['event']} run {run_id} on {run['head_branch']} at {commit}")
    with zipfile.ZipFile(io.BytesIO(sdk["hpclang-sdk.zip"])) as archive:
        helper = archive.read("share/hpclang/examples/notebook/prepare-port1.py")
    print("SDK SHA-256:", digest)
    manifests = download(repo, artifacts, "independent-notebook-inputs")
    transfers = {}
    for model in MODELS:
        classic = model in ("hp49gplus", "hp50g")
        suffix = "empty-port1" if classic else "independent"
        files = download(repo, artifacts, f"notebook-{model}-{suffix}")
        if classic and files.pop("prepare-port1.py", None) != helper:
            raise ValueError(f"{model}: preparation script differs from the verified SDK")
        if classic:
            expected = {"USER.HP", "COPY.HP", "DATA.HP"}
        elif model == "hp48gii":
            expected = {"notebook-independent.hp", "notebook-independent-port0.hp"}
        else:
            expected = {"HPGCC000.000", "HP39DIR.000", "HP39DIR.CUR", "HPCRESET.000"}
        if set(files) != expected:
            raise ValueError(f"{model}: unexpected transfer file set")
        manifest = Path(model) / "transfer.sha256"
        verify_transfers(model, files, manifests[manifest.as_posix()], "CI")
        if local_notebooks is not None:
            verify_transfers(model, files, (local_notebooks / manifest).read_bytes(), "local SDK")
        print(f"{model}: original-ROM job passed, {len(files)} transfer files verified")
        if classic:
            files["prepare-port1.py"] = helper
        transfers[model] = files
    if local_notebooks is not None:
        print("All six Notebook downloads match the local SDK build")
    return sdk["hpclang-sdk.zip"], transfers


def save_downloads(destination: Path, sdk: bytes, transfers: dict[str, dict[str, bytes]]) -> None:
    # Publish the directory only after every verified file has been written.
    with tempfile.TemporaryDirectory(dir=destination.parent) as temporary:
        release = Path(temporary) / "release"
        release.mkdir()
        (release / "hpclang-sdk.zip").write_bytes(sdk)
        for model, files in transfers.items():
            directory = release / model
            directory.mkdir()
            for name, data in files.items():
                (directory / name).write_bytes(data)
        if destination.exists() or destination.is_symlink():
            raise FileExistsError(f"output directory already exists: {destination}")
        release.rename(destination)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", type=int, help="CI / Core runtime run ID")
    parser.add_argument("--commit", required=True, help="expected full GitHub run head SHA")
    parser.add_argument("--repo", default="maxmixalex/hpclang", help="GitHub OWNER/REPO")
    parser.add_argument("--sdk-sha256", help="compare the inner SDK ZIP with a local release build")
    parser.add_argument(
        "--final",
        action="store_true",
        help="verify a main push against the local SDK archive and Notebook manifests",
    )
    parser.add_argument(
        "--native-ports",
        action="store_true",
        help="also check Stock Notebook and native port jobs in Core, Runtime and Objects",
    )
    parser.add_argument(
        "--local-notebooks", type=Path, help="compare with check.py --independent-notebooks output"
    )
    parser.add_argument(
        "--output-dir",
        type=Path,
        help="save the verified SDK and Notebook files in a new directory",
    )
    args = parser.parse_args()
    if not re.fullmatch(r"[0-9a-f]{40}", args.commit):
        parser.error("--commit requires a full lowercase Git commit SHA")
    if args.sdk_sha256 is not None and not re.fullmatch(r"[0-9a-f]{64}", args.sdk_sha256):
        parser.error("--sdk-sha256 requires a full lowercase SHA-256 digest")
    try:
        if args.output_dir and (args.output_dir.exists() or args.output_dir.is_symlink()):
            raise FileExistsError(f"output directory already exists: {args.output_dir}")
        sdk, transfers = verify(
            args.repo,
            args.run,
            args.commit,
            args.sdk_sha256,
            final=args.final,
            native_ports=args.native_ports,
            local_notebooks=args.local_notebooks,
        )
        if args.output_dir:
            save_downloads(args.output_dir, sdk, transfers)
            print(f"Verified downloads saved to {args.output_dir}")
    except (
        KeyError,
        OSError,
        ValueError,
        subprocess.CalledProcessError,
        zipfile.BadZipFile,
    ) as exc:
        parser.exit(1, f"{exc}\n")


if __name__ == "__main__":
    main()
