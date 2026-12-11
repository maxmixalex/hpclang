"""Check the SDK and six public Notebook downloads from a completed Core runtime run."""

import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import subprocess
import tempfile
import zipfile

MODELS = ("hp39gplus", "hp39gs", "hp40gs", "hp48gii", "hp49gplus", "hp50g")


def pages(repo, endpoint, key):
    page = 1
    while True:
        batch = json.loads(api(repo, f"{endpoint}?per_page=100&page={page}"))[key]
        yield from batch
        if len(batch) < 100:
            return
        page += 1


def api(repo, endpoint):
    return subprocess.check_output(["gh", "api", f"repos/{repo}/{endpoint}"])


def verify_stock_notebook(repo, commit):
    endpoint = "actions/workflows/e2e-runtime.yml/runs"
    runs = json.loads(api(repo, f"{endpoint}?head_sha={commit}&branch=main&event=push"))[
        "workflow_runs"
    ]
    if not runs:
        raise ValueError(f"no E2E / Runtime push on main for {commit}")
    run = max(runs, key=lambda item: item["run_number"])
    if (
        run["head_sha"] != commit
        or run["event"] != "push"
        or run["head_branch"] != "main"
        or run["conclusion"] != "success"
    ):
        raise ValueError(f"E2E / Runtime run {run['id']} has not passed for main at {commit}")
    jobs = {
        job["name"]: job["conclusion"]
        for job in pages(repo, f"actions/runs/{run['id']}/jobs", "jobs")
    }
    suites = {
        "notebook": MODELS,
        "notebook-entry": MODELS,
        "notebook-backup": ("hp48gii", "hp49gplus", "hp50g"),
        "notebook-export": ("hp49gplus", "hp50g"),
    }
    for suite, models in suites.items():
        for model in models:
            name = f"Stock / {suite} / {model}"
            if jobs.get(name) != "success":
                raise ValueError(f"{name}: application regression did not pass")
    print(f"E2E / Runtime run {run['id']}: Stock Notebook application regressions passed")


def download(repo, artifacts, name):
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


def verify_transfers(model, files, manifest, source):
    lines = manifest.decode("ascii").splitlines()
    for name, data in files.items():
        digest = hashlib.sha256(data).hexdigest()
        if f"{digest}  {name}" not in lines:
            raise ValueError(f"{model}/{name}: download differs from {source} manifest")
    if len(lines) != len(files):
        raise ValueError(f"{model}: unexpected entries in {source} manifest")


def verify(repo, run_id, commit, expected_sdk, *, final=False, local_notebooks=None):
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
    if final:
        verify_stock_notebook(repo, commit)
    jobs = {job["name"]: job["conclusion"] for job in pages(repo, endpoint + "/jobs", "jobs")}
    for model in MODELS:
        name = (
            "HP48gII independent Stock entry and return"
            if model == "hp48gii"
            else f"{model} independent Notebook save and relaunch"
        )
        if jobs.get(name) != "success":
            raise ValueError(f"{name}: original-ROM job did not pass")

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


def save_downloads(destination, sdk, transfers):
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


def main():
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
