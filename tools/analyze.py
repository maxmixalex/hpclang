#!/usr/bin/env python3
"""Analyze owned translation units using their real compiler arguments."""

import argparse
import json
import re
import shlex
import subprocess
import tempfile
from collections.abc import Sequence
from concurrent.futures import ThreadPoolExecutor, as_completed
from functools import cache
from pathlib import Path
from typing import TypedDict


def contract_test_analyzer_args(relative: str) -> list[str]:
    """Keep intentional moved-from contract checks local to their fixtures."""
    if relative in {
        "tests/unit/test_timer_cpp.cpp",
        "tests/e2e/system-services/timer.cpp",
    }:
        # cooperative_timer explicitly promises an empty, pollable source after
        # move. The generic Move heuristic does not know this custom contract.
        return [
            "--extra-arg=-Xanalyzer",
            "--extra-arg=-analyzer-disable-checker=cplusplus.Move",
        ]
    return []


def compile_key(
    arguments: Sequence[str], directory: Path | str
) -> tuple[tuple[str, ...], str | None]:
    """Deduplicate only understood invocations; unknown flags retain their cwd."""
    normalized = [arguments[0]]
    contextual = False
    index = 1
    independent = {
        "-c",
        "-pthread",
        "-ffreestanding",
        "-ffunction-sections",
        "-fdata-sections",
        "-fPIC",
        "-fPIE",
        "-fpic",
        "-fpie",
        "-fexceptions",
        "-frtti",
        "-nostdinc",
        "-nostdinc++",
        "-nostdlib",
    }
    while index < len(arguments):
        argument = arguments[index]
        index += 1
        if argument == "-o" and index < len(arguments):
            index += 1
            continue
        if argument in ("-I", "-isystem", "-iquote", "-include", "-imacros") and index < len(
            arguments
        ):
            operand = Path(arguments[index])
            normalized.extend((argument, str(operand)))
            contextual |= not operand.is_absolute()
            index += 1
            continue
        if argument.startswith("-I") and len(argument) > 2:
            include_dir = argument[2:]
            normalized.extend(("-I", include_dir))
            contextual |= not Path(include_dir).is_absolute()
            continue
        normalized.append(argument)
        if argument in independent or re.fullmatch(
            r"-(?:[DUW].+|O[0-3gsz]|g[0-3]?|std=.+|-target=.+|"
            r"m(?:arch|cpu|fpu|float-abi|abi)=.+|mthumb|marm|fno-[a-z-]+)",
            argument,
        ):
            continue
        if not Path(argument).is_absolute():
            contextual = True
    return tuple(normalized), str(directory) if contextual else None


def owned_sources(root: Path) -> set[str]:
    """Include new authored files before staging; retain Git's ignore boundaries."""
    return set(
        subprocess.check_output(
            ["git", "ls-files", "--cached", "--others", "--exclude-standard", "-z"],
            cwd=root,
            text=True,
        ).split("\0")
    ) - {""}


class CompileEntry(TypedDict):
    directory: str
    file: str
    arguments: list[str]


@cache
def system_includes(compiler: str, flags: tuple[str, ...], language: str) -> list[str]:
    """Let the selected ATfE driver resolve the matching C/C++ multilib."""
    result = subprocess.run(
        [compiler, *flags, "-E", "-x", language, "-v", "-"],
        input="",
        capture_output=True,
        text=True,
        check=True,
    )
    listing = result.stderr.partition("#include <...> search starts here:")[2]
    body, footer, _ = listing.partition("End of search list.")
    paths = [line.strip() for line in body.splitlines() if line.strip()]
    if not footer or not paths or not all(Path(path).is_dir() for path in paths):
        raise RuntimeError(f"Could not read {language} include paths from {compiler}")
    # The standalone clang-tidy driver has no ATfE multilib configuration.
    # Explicit paths prevent it from falling back to headers for the host.
    return ["-nostdinc", *(flag for path in paths for flag in ("-isystem", path))]


def tidy_includes(arguments: list[str], suffix: str) -> list[str]:
    flags = tuple(
        arg
        for arg in arguments
        if arg in ("-marm", "-mthumb")
        or arg.startswith(
            (
                "--target=",
                "--sysroot=",
                "-march=",
                "-mabi=",
                "-mfpu=",
                "-mfloat-abi=",
                "-mcpu=",
                "-stdlib=",
            )
        )
    )
    return system_includes(arguments[0], flags, "c" if suffix == ".c" else "c++")


def check_coverage(root: Path, owned: set[str], analyzed: set[str]) -> None:
    """Reject production or example sources absent from all selected databases."""
    required = {
        name
        for name in owned
        if name.startswith(("platform/", "runtime/", "examples/"))
        and not name.startswith("runtime/fonts/generated/")
        and Path(name).suffix in {".c", ".cc", ".cpp", ".cxx"}
        and (root / name).is_file()
        and not (root / name).is_symlink()
    }
    missing = sorted(required - analyzed)
    if missing:
        raise SystemExit("No compile command for: " + ", ".join(missing))
    print(
        f"Clang analysis: {len(required)} platform, runtime and example sources covered", flush=True
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tool", help="clang-check or clang-tidy executable")
    parser.add_argument(
        "--tidy", action="store_true", help="apply the repository .clang-tidy rules"
    )
    parser.add_argument(
        "--require-coverage",
        action="store_true",
        help="require a compile command for all platform, runtime and example translation units",
    )
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--host-build", action="append", default=[], type=Path)
    parser.add_argument("--arm-build", action="append", default=[], type=Path)
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if not args.host_build and not args.arm_build:
        parser.error("at least one host or ARM build is required")
    root = Path(__file__).resolve().parent.parent
    owned = owned_sources(root)
    entries: dict[tuple[str, tuple[tuple[str, ...], str | None]], CompileEntry] = {}
    configurations = 0
    for build, embedded in [(p, False) for p in args.host_build] + [
        (p, True) for p in args.arm_build
    ]:
        database = json.loads((build / "compile_commands.json").read_text())
        sources = set()
        host_target = None
        if not embedded:
            first = database[0]
            compiler = (first.get("arguments") or shlex.split(first["command"]))[0]
            host_target = subprocess.check_output([compiler, "-dumpmachine"], text=True).strip()
        for entry in database:
            source = Path(entry["file"]).resolve()
            if not source.is_relative_to(root) or source.suffix not in (
                ".c",
                ".cc",
                ".cpp",
                ".cxx",
            ):
                continue
            relative = source.relative_to(root)
            if relative.as_posix() not in owned:
                continue
            if relative.parts[0] == "third_party" or relative.parts[:3] == (
                "runtime",
                "fonts",
                "generated",
            ):
                continue
            sources.add(source)
            arguments = entry.get("arguments") or shlex.split(entry["command"])
            if embedded and args.tidy:
                # libTooling infers a multilib file from argv[0]. Only the real
                # ATfE driver can parse it, so give tidy its own driver name.
                driver = "clang" if source.suffix == ".c" else "clang++"
                arguments = [driver, *arguments[1:], *tidy_includes(arguments, source.suffix)]
            if host_target:
                arguments = [*arguments, f"--target={host_target}"]
            directory = Path(entry["directory"]).resolve()
            key = (str(source), compile_key(arguments, directory))
            entries.setdefault(
                key,
                {
                    "directory": str(directory),
                    "file": str(source),
                    "arguments": arguments,
                },
            )
            configurations += 1
        if not sources:
            raise SystemExit(f"{build}: no owned C/C++ translation units")
        print(f"Clang analysis: {build}: {len(sources)} translation units", flush=True)
    print(
        f"Clang analysis: {configurations} compile entries, {len(entries)} unique configurations",
        flush=True,
    )
    if args.require_coverage:
        check_coverage(
            root,
            owned,
            {Path(entry["file"]).relative_to(root).as_posix() for entry in entries.values()},
        )
    with tempfile.TemporaryDirectory(prefix="hpclang-analysis-") as temporary:
        database = Path(temporary)
        (database / "compile_commands.json").write_text(json.dumps(list(entries.values())))
        tasks = []
        for filename in sorted({entry["file"] for entry in entries.values()}):
            command = [
                args.tool,
                "--quiet" if args.tidy else "--analyze",
                "-p",
                str(database),
                filename,
            ]
            if args.tidy:
                if contract_test_analyzer_args(Path(filename).relative_to(root).as_posix()):
                    command.append("--checks=-clang-analyzer-cplusplus.Move")
                tasks.append(command)
                continue
            command += ["--extra-arg=-Xanalyzer", "--extra-arg=-analyzer-werror"]
            # Runtime ROM/MMIO code is also compiled by host unit-test targets.
            # Fixed-address access is intentional in this embedded SDK.
            command += [
                "--extra-arg=-Xanalyzer",
                "--extra-arg=-analyzer-disable-checker=core.FixedAddressDereference",
            ]
            command += contract_test_analyzer_args(Path(filename).relative_to(root).as_posix())
            tasks.append(command)

        def run(command: list[str]) -> tuple[int, str]:
            result = subprocess.run(
                command, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False
            )
            return result.returncode, result.stdout

        failed = False
        with ThreadPoolExecutor(max_workers=args.jobs) as workers:
            futures = [workers.submit(run, command) for command in tasks]
            for completed, future in enumerate(as_completed(futures), 1):
                code, output = future.result()
                failed |= code != 0
                if output:
                    print(output, end="", flush=True)
                if completed % 25 == 0 or completed == len(tasks):
                    print(
                        f"Clang analysis: {completed}/{len(tasks)} sources completed",
                        flush=True,
                    )
        return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
