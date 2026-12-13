"""Run hpclang repository tasks from any directory with Python 3.12+."""

from __future__ import annotations

import argparse
import os
import shlex
import subprocess
import sys
from collections.abc import Iterable, Sequence
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
UNIT = BUILD / "unit"
NATIVE = {".c", ".h", ".cc", ".cpp", ".cxx", ".hpp"}
EXCLUDED = ("third_party/", "runtime/fonts/generated/", "build/", "dist/", "site/", "research/")
TASKS = {
    "check": "Run Python, shell, native and documentation checks",
    "static-check": "Check Python style, types and shell scripts",
    "lint-check": "Run Ruff and ShellCheck",
    "format-check": "Check Python and native formatting",
    "format": "Format Python and native sources",
    "type-check": "Run strict mypy on all maintained Python files",
    "python-test": "Run Python unit tests",
    "python-check": "Run static checks and Python tests",
    "cpp-configure": "Configure the host test build",
    "cpp-build": "Build the host tests",
    "cpp-test": "Build and run the host test suite, including Python",
    "cpp-format": "Format C and C++ sources",
    "cpp-format-check": "Check C and C++ formatting",
    "cpp-tidy": "Run clang-tidy against host and ARM compile commands",
    "analyze": "Run the ATfE Clang static analyzer",
    "cpp-check": "Check native formatting and analysis, then run the host suite",
    "fonts": "Inspect, regenerate, audit or preview font assets",
    "docs": "Check documentation and build the site in strict mode",
    "sdk": "Install a relocatable source SDK",
    "package": "Build and test the SDK archive before publishing it locally",
    "e2e": "Build an emulator test application",
    "e2e-matrix": "List or build the runtime and object test matrices",
}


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
        for group in batches(p for p in files if p.endswith(".py")):
            run("ruff", "format", *(["--check"] if check else []), "--", *group)


def lint(files: Sequence[str]) -> None:
    for group in batches(p for p in files if p.endswith(".py")):
        run("ruff", "check", "--", *group)
    for group in batches(p for p in files if p.endswith(".sh")):
        run("shellcheck", "-S", "warning", "--", *group)


def type_check(files: Sequence[str]) -> None:
    # Many standalone harnesses use a local verify.py, run.py or build.py.
    # They run in separate import contexts and must not shadow one another.
    groups: dict[Path, list[str]] = {}
    for name in files:
        if name.endswith(".py"):
            groups.setdefault(Path(name).parent, []).append(name)
    for group in groups.values():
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


def databases() -> list[str]:
    arm = toolchain()
    configure_host()
    arguments = ["--host-build", str(UNIT)]
    env = {**os.environ, "PATH": str(arm / "bin") + os.pathsep + os.environ["PATH"]}
    for pattern in (
        "tests/e2e/CMakeLists.txt",
        "tests/e2e/*/CMakeLists.txt",
        "examples/*/CMakeLists.txt",
    ):
        for project in sorted(ROOT.glob(pattern)):
            source = project.parent.relative_to(ROOT)
            build = BUILD / "analysis-arm" / source
            run(
                "cmake",
                "-S",
                source,
                "-B",
                build,
                f"-DCMAKE_TOOLCHAIN_FILE={ROOT / 'cmake/toolchains/hpclang-armv4t.cmake'}",
                f"-DHPCLANG_ROOT={ROOT}",
                f"-Dhpclang_DIR={ROOT / 'cmake'}",
                "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
                env=env,
            )
            arguments.extend(["--arm-build", str(build)])
    return arguments


def native_analysis(task: str, jobs: int) -> None:
    base = [sys.executable, "tools/analyze.py", "--jobs", str(jobs)]
    db = databases()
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


def parse_args(argv: Sequence[str] | None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="task", required=True)
    for name, description in TASKS.items():
        command = sub.add_parser(name, help=description, description=description)
        if name in {"check", "analyze", "cpp-build", "cpp-test", "cpp-tidy", "cpp-check"}:
            command.add_argument("-j", "--jobs", type=int, default=min(os.cpu_count() or 2, 4))
        if "format" in name:
            if not name.endswith("-check"):
                command.add_argument("--check", action="store_true")
            command.add_argument(
                "paths", nargs="*", help="files or directories relative to the caller"
            )
        if name == "fonts":
            command.add_argument("operation", choices=("source", "regenerate", "audit", "report"))
            command.add_argument("options", nargs=argparse.REMAINDER)
        if name == "sdk":
            command.add_argument("--prefix", type=Path, default=BUILD / "installed")
        if name == "package":
            command.add_argument(
                "--output-archive", type=Path, default=ROOT / "dist/hpclang-sdk.zip"
            )
            command.add_argument("--compare-source", type=Path)
            command.add_argument("--aplet-assets", type=Path)
            command.add_argument("--aplet-tool", type=Path)
            command.add_argument("--independent-notebooks", type=Path)
        if name in {"e2e", "e2e-matrix"}:
            command.add_argument("-j", "--jobs", type=int, default=2)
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
    elif task == "lint-check":
        lint(sources())
    elif task == "type-check":
        type_check(sources())
    elif task == "docs":
        docs()
    elif task == "fonts":
        # Keep the font maintenance modules optional for SDK-only tasks.
        from fonts import audit, hpclang_font, regenerate, report

        entry = {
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
    elif task == "e2e-matrix":
        from e2e.matrix import load_matrix

        matrix = load_matrix(args.group)
        if args.build:
            matrix.compile(toolchain(), args.jobs)
        elif args.stock_assets:
            matrix.stock_assets()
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
