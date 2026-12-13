"""Run hpclang repository tasks from any directory with Python 3.12+."""

from __future__ import annotations

import argparse
import json
import os
import runpy
import shlex
import subprocess
import sys
import tomllib
from collections.abc import Callable, Iterable, Sequence
from pathlib import Path

from e2e import recovery

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
UNIT = BUILD / "unit"
RECOVERY_CLIENT = recovery.PROJECT / "application"
NATIVE = {".c", ".h", ".cc", ".cpp", ".cxx", ".hpp"}
EXCLUDED = ("third_party/", "runtime/fonts/generated/", "build/", "dist/", "site/", "research/")


def task_descriptions() -> dict[str, str]:
    """Read the command names and help shared by Poe and the direct CLI."""
    config = tomllib.loads((ROOT / "pyproject.toml").read_text(encoding="utf-8"))
    return {name: entry["help"] for name, entry in config["tool"]["poe"]["tasks"].items()}


def run(*args: str | Path, env: dict[str, str] | None = None) -> None:
    command = [str(arg) for arg in args]
    print(
        "+",
        shlex.join(command[:10]),
        f"… ({len(args)} arguments)" if len(args) > 10 else "",
        flush=True,
    )
    subprocess.run(command, cwd=ROOT, env=env, check=True)


def sources(paths: Sequence[str] = ()) -> list[str]:
    """Check tracked and new files, excluding vendored and generated trees."""
    names = (
        subprocess.check_output(
            ["git", "ls-files", "--cached", "--others", "--exclude-standard", "-z"],
            cwd=ROOT,
        )
        .decode("utf-8")
        .split("\0")
    )
    owned = {
        p
        for p in names
        if p and not p.startswith(EXCLUDED) and (ROOT / p).is_file() and not (ROOT / p).is_symlink()
    }
    if not paths:
        return sorted(owned)
    selected = set()
    for value in paths:
        path = Path(value).resolve().relative_to(ROOT).as_posix()
        matches = {
            name for name in owned if path == "." or name == path or name.startswith(path + "/")
        }
        if not matches:
            raise ValueError(f"No maintained sources at {value}")
        selected.update(matches)
    return sorted(selected)


def batches(files: Iterable[str]) -> Iterable[list[str]]:
    """Leave room for the executable and flags on Windows command lines."""
    group: list[str] = []
    length = 0
    for path in files:
        if length + len(path) + 3 > 12000 and group:
            yield group
            group, length = [], 0
        group.append(path)
        length += len(path) + 3
    if group:
        yield group


def format_files(files: Sequence[str], *, check: bool, native: bool, python: bool) -> None:
    if native:
        flags = ["--dry-run", "--Werror"] if check else ["-i"]
        for group in batches(p for p in files if Path(p).suffix in NATIVE):
            run("clang-format", *flags, "--", *group)
    if python:
        for group in batches(p for p in files if p.endswith((".py", ".md"))):
            run("ruff", "format", *(["--check"] if check else []), "--", *group)


def lint(files: Sequence[str]) -> None:
    for group in batches(p for p in files if p.endswith(".py")):
        # Package moves can change Ruff's import groups without changing the importer.
        run("ruff", "check", "--no-cache", "--", *group)
    for group in batches(p for p in files if p.endswith(".sh")):
        run("shellcheck", "-S", "warning", "--", *group)


def type_check(files: Sequence[str]) -> None:
    for group in batches(p for p in files if p.endswith(".py")):
        run(sys.executable, "-m", "mypy", "--config-file", "pyproject.toml", *group)


def toolchain() -> Path:
    path = os.getenv("ATFE")
    if not path or not (Path(path) / "bin" / "clang").is_file():
        raise ValueError("Set ATFE to the extracted Arm Toolchain for Embedded directory")
    return Path(path).resolve()


def configure_host() -> None:
    run(
        "cmake",
        "-S",
        "tests/unit",
        "-B",
        UNIT,
        "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
        f"-DPython3_EXECUTABLE={sys.executable}",
    )


def launcher_database(arm: Path) -> Path:
    """The SDK launcher drives Clang directly, outside CMake."""
    launcher = runpy.run_path(str(ROOT / "tools/build-launchers.py"))
    inputs: Callable[[Path], list[tuple[Path, str]]] = launcher["stage1_inputs"]
    flags: Callable[[Path, Path], list[str]] = launcher["compile_flags"]
    build = BUILD / "analysis-arm/launchers"
    build.mkdir(exist_ok=True, parents=True)
    entries = [
        {
            "directory": str(build),
            "file": str(source),
            "arguments": [
                str(arm / "bin/clang"),
                *flags(ROOT, source),
                "-c",
                str(source),
                "-o",
                name + ".o",
            ],
        }
        for source, name in inputs(ROOT)
        if source.suffix == ".c" and "third_party" not in source.relative_to(ROOT).parts
    ]
    (build / "compile_commands.json").write_text(json.dumps(entries), encoding="utf-8")
    return build


def arm_projects() -> Iterable[tuple[Path, str, tuple[str, ...]]]:
    """Configure standalone CMake clients and the options that add source files."""
    for name in sources():
        project = Path(name)
        if project.name != "CMakeLists.txt" or not name.startswith(
            ("tests/e2e/", "tests/font-cmake/", "examples/")
        ):
            continue
        relative = project.parent
        if relative == recovery.PROJECT:
            for mode, flags in recovery.variants().items():
                yield relative, "" if mode == "normal" else "-" + mode, flags
            continue
        options = ("-DHPCLANG_BUILD_MODEL=hp50g",) if relative == RECOVERY_CLIENT else ()
        yield relative, "", options
    app = Path("tests/e2e")
    yield app, "-storage", ("-DHPCLANG_E2E_STORAGE=ON",)
    yield app, "-keyboard", ("-DHPCLANG_E2E_KEYBOARD=ON",)
    for policy in ("exit", "_Exit"):
        yield app / "system-services", "-" + policy, (f"-DHPCLANG_E2E_SOUND_EXIT={policy}",)


def databases(jobs: int) -> list[str]:
    arm = toolchain()
    configure_host()
    arguments = ["--host-build", str(UNIT), "--arm-build", str(launcher_database(arm))]
    # Only find_package clients need this hint. Standalone fixtures locate
    # the runtime relative to their own source directory.
    env = {
        **os.environ,
        "PATH": str(arm / "bin") + os.pathsep + os.environ["PATH"],
        "hpclang_DIR": str(ROOT / "cmake"),
    }
    for source, suffix, options in arm_projects():
        build = BUILD / "analysis-arm" / (str(source) + suffix)
        run(
            "cmake",
            "-S",
            source,
            "-B",
            build,
            f"-DCMAKE_TOOLCHAIN_FILE={ROOT / 'cmake/toolchains/hpclang-armv4t.cmake'}",
            "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
            # Clear cached paths from earlier runs and let nested SDK
            # clients use HPCLANG_ROOT with CMake 3.27 and later.
            "-UHPCLANG_ROOT",
            "-Uhpclang_DIR",
            "-DCMAKE_POLICY_DEFAULT_CMP0144=NEW",
            *options,
            env=env,
        )
        if source == RECOVERY_CLIENT:
            run(
                "cmake",
                "--build",
                build,
                "--target",
                "analysis_headers",
                "--parallel",
                str(jobs),
                env=env,
            )
        arguments.extend(["--arm-build", str(build)])
    return arguments


def native_analysis(task: str, jobs: int) -> None:
    base = [sys.executable, "tools/analyze.py", "--require-coverage", "--jobs", str(jobs)]
    db = databases(jobs)
    if task != "analyze":
        run(*base, "clang-tidy", "--tidy", *db)
    if task != "cpp-tidy":
        run(*base, toolchain() / "bin/clang-check", *db)


def host(task: str, jobs: int, *, configured: bool = False) -> None:
    if not configured:
        configure_host()
    if task == "cpp-configure":
        return
    run("cmake", "--build", UNIT, "--parallel", str(jobs))
    if task != "cpp-build":
        run("ctest", "--test-dir", UNIT, "--parallel", str(jobs), "--output-on-failure")


def docs() -> None:
    run(sys.executable, "-m", "unittest", "discover", "-s", "tests/docs")
    run(sys.executable, "tools/check_docs.py")
    run("zensical", "build", "--clean", "--strict")
    run(sys.executable, "tools/check_docs.py", "--rendered")


def parse_args(argv: Sequence[str] | None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="task", required=True)
    for name, description in task_descriptions().items():
        command = sub.add_parser(name, help=description, description=description)
        if name in {"check", "analyze", "cpp-build", "cpp-test", "cpp-tidy", "cpp-check"}:
            command.add_argument(
                "-j",
                "--jobs",
                type=int,
                default=min(os.cpu_count() or 2, 4),
                help="parallel jobs (default: %(default)s)",
            )
        if name == "clean":
            command.add_argument(
                "--apply",
                action="store_true",
                help="delete the listed directories after checks have stopped",
            )
        if "format" in name:
            if not name.endswith("-check"):
                command.add_argument(
                    "--check",
                    action="store_true",
                    help="report differences without modifying files",
                )
            command.add_argument(
                "paths", nargs="*", help="files or directories relative to the caller"
            )
        if name == "fonts":
            command.add_argument(
                "operation", choices=("check", "source", "regenerate", "audit", "report")
            )
            command.add_argument("options", nargs=argparse.REMAINDER)
        if name == "sdk":
            command.add_argument(
                "--prefix",
                type=Path,
                default=BUILD / "installed",
                help="SDK destination (default: build/installed)",
            )
        if name == "package":
            command.add_argument(
                "--output-archive",
                type=Path,
                default=ROOT / "dist/hpclang-sdk.zip",
                help="write the verified archive here (default: dist/hpclang-sdk.zip)",
            )
            command.add_argument(
                "--compare-source",
                type=Path,
                help="build the second archive from a different checkout",
            )
            command.add_argument(
                "--aplet-assets",
                type=Path,
                help="prepared HP39 data directory (requires --aplet-tool)",
            )
            command.add_argument(
                "--aplet-tool",
                type=Path,
                help="path to hp2aplet for HP39 checks (requires --aplet-assets)",
            )
            command.add_argument(
                "--independent-notebooks",
                type=Path,
                help="export six verified Notebook builds to a new directory (requires HP39 resources)",
            )
        if name == "recovery-build":
            command.add_argument(
                "--slot",
                default=recovery.DEFAULT_SLOT,
                help="journal slot for the configuration test (default: %(default)s)",
            )
        if name in {"e2e", "e2e-matrix", "recovery-build"}:
            command.add_argument(
                "-j", "--jobs", type=int, default=2, help="parallel jobs (default: %(default)s)"
            )
        if name == "e2e-direct":
            command.add_argument("suite", help="Direct suite in tests/e2e/runtime-suites.json")
            command.add_argument(
                "--dist",
                type=Path,
                help="portable x50ng bundle (default: HPCLANG_X50NG_DIST or build/x50ng/dist)",
            )
            command.add_argument("--family", required=True, choices=("hp39", "hp48", "hp4950"))
            command.add_argument(
                "--model", default="", help="limit execution to a model in the family"
            )
            command.add_argument(
                "--input", type=Path, help="application directory (default: build/e2e-SUITE)"
            )
        if name == "e2e-matrix":
            command.add_argument("group", choices=("runtime", "objects"))
            actions = command.add_mutually_exclusive_group()
            actions.add_argument(
                "--build", action="store_true", help="compile every selected application"
            )
            actions.add_argument(
                "--stock-assets",
                action="store_true",
                help="prepare Stock installation files for the compiled applications",
            )
            command.add_argument(
                "--suite",
                help="prepare Stock assets only for this suite (requires --stock-assets)",
            )
            command.add_argument(
                "--github-output",
                type=Path,
                help="append job matrices to a GitHub Actions output file",
            )
        if name == "e2e":
            command.add_argument(
                "suite",
                nargs="?",
                default="runtime",
                help="application to build (default: runtime), e.g. ui, notebook or font-gallery",
            )
            command.add_argument(
                "--output",
                type=Path,
                help="dedicated build directory, replaced on success (default: build/e2e-SUITE)",
            )
            command.add_argument(
                "--family", choices=("hp39", "hp48", "hp4950", "all"), default="all"
            )
            command.add_argument(
                "--model",
                default="universal",
                help="target calculator, e.g. hp39gs or hp50g (default: universal)",
            )
    args = parser.parse_args(argv)
    if args.task == "e2e-matrix" and args.suite is not None and not args.stock_assets:
        parser.error("--suite requires --stock-assets")
    if getattr(args, "jobs", 1) < 1:
        parser.error("--jobs must be positive")
    return args


def dispatch(args: argparse.Namespace) -> None:
    task = args.task
    if "format" in task:
        format_files(
            sources(args.paths),
            check=task.endswith("-check") or getattr(args, "check", False),
            native=True,
            python=not task.startswith("cpp-"),
        )
    elif task == "clean":
        from clean import clean

        clean(ROOT, sources(), apply=args.apply)
    elif task == "lint-check":
        lint(sources())
    elif task == "type-check":
        type_check(sources())
    elif task == "docs":
        markdown = [name for name in sources() if name.endswith(".md")]
        format_files(markdown, check=True, native=False, python=True)
        docs()
    elif task == "fonts":
        # Keep the font maintenance modules optional for SDK-only tasks.
        from fonts import audit, check, hpclang_font, regenerate, report

        entry = {
            "check": check.main,
            "source": hpclang_font.main,
            "regenerate": regenerate.main,
            "audit": audit.main,
            "report": report.main,
        }
        status = entry[args.operation](args.options)
        if status:
            raise SystemExit(status)
    elif task == "sdk":
        run("cmake", "-S", ".", "-B", BUILD / "sdk")
        run("cmake", "--install", BUILD / "sdk", "--prefix", args.prefix.resolve())
    elif task == "package":
        toolchain()
        options = []
        for key, value in vars(args).items():
            if isinstance(value, Path):
                options.extend(["--" + key.replace("_", "-"), str(value.resolve())])
        run(sys.executable, "tests/sdk/check.py", *options)
    elif task == "recovery-build":
        recovery.build(toolchain(), args.jobs, args.slot)
    elif task == "e2e-direct":
        from e2e import direct

        direct.run(args.suite, args.family, args.model, args.input, args.dist)
    elif task == "e2e-matrix":
        from e2e.matrix import load_matrix

        matrix = load_matrix(args.group)
        if args.build:
            matrix.compile(toolchain(), args.jobs)
        elif args.stock_assets:
            matrix.stock_assets(args.suite)
        if not args.stock_assets or args.github_output:
            matrix.write(args.github_output)
    elif task == "e2e":
        from e2e.build import build

        output = args.output if args.output else BUILD / ("e2e-" + args.suite)
        build(args.suite, output, toolchain(), args.family, args.model, args.jobs)
    elif task in {"cpp-tidy", "analyze"}:
        native_analysis(task, args.jobs)
    elif task in {"cpp-build", "cpp-test", "cpp-configure"}:
        host(task, getattr(args, "jobs", 1))
    else:
        if task in {"static-check", "python-check", "check"}:
            files = sources()
            lint(files)
            format_files(files, check=True, native=False, python=True)
            type_check(files)
        if task in {"python-test", "python-check"}:
            run(sys.executable, "-m", "unittest", "discover", "-s", "tests/unit", "-p", "test_*.py")
        if task in {"cpp-check", "check"}:
            format_files(sources(), check=True, native=True, python=False)
            native_analysis(task, args.jobs)
            host(task, args.jobs, configured=True)
        if task == "check":
            docs()


def main(argv: Sequence[str] | None = None) -> int:
    try:
        dispatch(parse_args(argv))
    except subprocess.CalledProcessError as error:
        return error.returncode
    except (OSError, ValueError) as error:
        print(f"hpclang: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
