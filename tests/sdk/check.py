"""Build external examples after relocating an installed SDK."""

from __future__ import annotations

import argparse
import filecmp
import hashlib
import json
import os
import re
import runpy
import shutil
import subprocess
import sys
import tempfile
import zipfile
import zlib
from collections.abc import Sequence
from contextlib import ExitStack
from pathlib import Path
from urllib.parse import unquote, urlsplit

# These projects package HP39 Aplets directly, without injecting a target
# into the installed examples. Other clients exercise the explicit writer.
APLET_NAMES = {
    "hello_c": b"Hello C",
    "hello_cpp": b"Hello C++",
    "checklist": b"Checklist",
    "declarative_ui": b"HP Devices",
    "declarative_ui_cpp": b"HP Counter",
    "hpgcc_window": b"HP Window",
    "tone": b"Tone",
}


def run(*args: str | Path, env: dict[str, str]) -> None:
    result = subprocess.run(args, env=env, capture_output=True, text=True, check=False)
    if result.returncode:
        raise RuntimeError(f"{args!r}\n{result.stdout}\n{result.stderr}")


def check_hello_glyphs(build: Path, c_greeting: str, env: dict[str, str]) -> None:
    """Both Hello apps name their font hello_font but select different glyphs."""
    for target, greeting in (("hello_c", c_greeting), ("hello_cpp", "Hello C++")):
        symbols = subprocess.check_output(
            ["llvm-nm", "--defined-only", str(build / f"{target}.elf")], text=True, env=env
        )
        actual = {
            int(cp) for cp in re.findall(r"\bhpclang_font_\w+_cp(\d+)$", symbols, re.MULTILINE)
        }
        expected = set(map(ord, greeting))
        if actual != expected:
            raise AssertionError(
                f"{target} font for {greeting!r}: missing {sorted(expected - actual)}, "
                f"unexpected {sorted(actual - expected)}"
            )


def check_notebook_port1_data(directory: Path, append_nibbles: int) -> None:
    """Decode the transfer object at its configured Stock installation address."""
    data = (directory / "notebook-independent/DATA.HP").read_bytes()
    image = (directory / "notebook_port1.hpc").read_bytes()[16:]
    # HP binary header followed by the five-nibble DOCSTR tag and length.
    header = int.from_bytes(data[8:13], "little")
    payload = data[13:]
    if (
        data[:8] != b"HPHP49-C"
        or header & 0xFFFFF != 0x2A2C
        or header >> 20 != 5 + 2 * len(payload)
    ):
        raise AssertionError("invalid Notebook Port 1 transfer string")
    # The named backup and string occupy 34 nibbles before the payload.
    start = append_nibbles + 34
    padding = -start % 8192
    if not image or len(image) > 22 * 4096:
        raise AssertionError(f"Notebook image is {len(image)} bytes, expected 1 to {22 * 4096}")
    if start + 2 * len(payload) + 16 > 0x40000:
        raise AssertionError("Notebook backup and terminator exceed Port 1")
    expected_size = (padding + 1) // 2 + len(image) + (-len(image) % 4096)
    expected_bits = int.from_bytes(image, "little") << (4 * padding)
    if len(payload) != expected_size or int.from_bytes(payload, "little") != expected_bits:
        raise AssertionError(f"Notebook payload mispacked for Port 1 offset {append_nibbles}")


def ui_guide_example(package: Path) -> str:
    """Use the same view that readers copy from the installed guide."""
    guide = (package / "docs/declarative-ui.md").read_text(encoding="utf-8")
    examples: list[str] = [
        code
        for code in re.findall(r"^```c\n(.*?)^```$", guide, re.MULTILINE | re.DOTALL)
        if "int checklist_view(" in code
    ]
    if len(examples) != 1:
        raise AssertionError("expected one C checklist view in the installed UI guide")
    header = (package / "examples/checklist/view.h").read_text(encoding="utf-8")
    if examples[0] not in header:
        raise AssertionError("UI guide differs from the installed checklist example")
    return examples[0]


def check_public_headers(package: Path, work: Path, env: dict[str, str]) -> None:
    """Compile public headers in isolated C and C++ translation units, plus the C view."""
    source = work / "public header client"
    source.mkdir()
    include = package / "include/hpclang"
    c_headers = sorted(include.glob("*.h"))
    cpp_headers = sorted(include.glob("*.hpp"))
    if not c_headers or not cpp_headers:
        raise AssertionError("installed SDK must provide both C and C++ headers")
    c_sources = ["checklist.c"]
    for header in c_headers:
        client = source / (header.name + ".c")
        client.write_text(f"#include <hpclang/{header.name}>\n", encoding="utf-8")
        c_sources.append(client.name)
    (source / "checklist.c").write_text(ui_guide_example(package), encoding="utf-8")
    lines = [
        "cmake_minimum_required(VERSION 3.20)",
        "project(public_headers LANGUAGES C CXX)",
        f'include_directories("{include.parent.as_posix()}")',
        f"add_library(c_headers OBJECT {' '.join(c_sources)})",
        "set_target_properties(c_headers PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)",
        "target_compile_options(c_headers PRIVATE -Werror)",
    ]
    for header in cpp_headers:
        target = header.stem.replace("-", "_")
        standard = 20 if header.name == "display.hpp" else 17
        (source / (target + ".cpp")).write_text(
            f"#include <hpclang/{header.name}>\n"
            "#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(__GXX_RTTI)\n"
            '#error "installed embedded profile must disable exceptions and RTTI"\n'
            "#endif\n"
            f"static_assert(__cplusplus == {202002 if standard == 20 else 201703}L);\n",
            encoding="utf-8",
        )
        lines.extend(
            [
                f"add_library({target} OBJECT {target}.cpp)",
                (
                    f"set_target_properties({target} PROPERTIES CXX_STANDARD {standard} "
                    "CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)"
                ),
            ]
        )
    (source / "CMakeLists.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    build = work / "public header build"
    run(
        "cmake",
        "-S",
        str(source),
        "-B",
        str(build),
        f"-DCMAKE_TOOLCHAIN_FILE={package / 'cmake/toolchains/hpclang-armv4t.cmake'}",
        env=env,
    )
    run("cmake", "--build", str(build), "--parallel", "2", env=env)
    print(f"Installed SDK: {len(c_headers)} standalone C headers and C checklist view PASS")
    print(f"Installed SDK: {len(cpp_headers)} standalone C++ headers/profile PASS")


def check_sdk_archive(
    sources: Sequence[Path], prefixes: Sequence[Path], sdk: Path, work: Path, env: dict[str, str]
) -> Path:
    archives = [work / "sdk-first.zip", work / "sdk-second.zip"]
    for index, (source, location) in enumerate(zip(sources, prefixes, strict=True)):
        installer = work / f"installer-{index}"
        run("cmake", "-S", str(source), "-B", str(installer), env=env)
        run("cmake", "--install", str(installer), "--prefix", str(location), env=env)
        if os.name == "posix":
            run(str(location / "share/hpclang/tools/hpclang-pack.py"), "--help", env=env)
        if index:
            for path in location.rglob("*"):
                if path.is_file():
                    os.utime(path, (1700000000, 1700000000))
        run(
            sys.executable,
            str(source / "tools/package-sdk.py"),
            "--prefix",
            str(location),
            "--output",
            str(archives[index]),
            env=env,
        )
        shutil.rmtree(location)
        shutil.rmtree(installer)
    if not filecmp.cmp(archives[0], archives[1], shallow=False):
        manifests = []
        for path in archives:
            with zipfile.ZipFile(path) as archive:
                manifests.append(json.loads(archive.read("hpclang-sdk-manifest.json"))["files"])
        first, second = manifests
        changed = sorted(
            name for name in first.keys() | second.keys() if first.get(name) != second.get(name)
        )
        if changed:
            raise AssertionError(
                f"Nonreproducible SDK distribution archive. Differing entries: {len(changed)}\n"
                + "\n".join(changed[:20])
            )
        raise AssertionError("Nonreproducible SDK ZIP bytes with identical file manifests")
    with zipfile.ZipFile(archives[0]) as archive:
        manifest = json.loads(archive.read("hpclang-sdk-manifest.json"))
        if archive.namelist() != [*sorted(manifest["files"]), "hpclang-sdk-manifest.json"]:
            raise AssertionError("SDK entries must match the manifest in canonical path order")
        for name, entry in manifest["files"].items():
            data = archive.read(name)
            if len(data) != entry["size"] or hashlib.sha256(data).hexdigest() != entry["sha256"]:
                raise AssertionError("SDK archive content mismatch: " + name)
            if (archive.getinfo(name).external_attr >> 16) & 0o777 != entry["mode"]:
                raise AssertionError("SDK archive mode mismatch: " + name)
    sdk.mkdir()
    run("cmake", "-E", "chdir", str(sdk), "cmake", "-E", "tar", "xf", str(archives[0]), env=env)
    if os.name == "posix":
        for name, entry in manifest["files"].items():
            if ((sdk / name).stat().st_mode ^ entry["mode"]) & 0o100:
                raise AssertionError("SDK extraction changed owner execute permission: " + name)
        run(str(sdk / "share/hpclang/tools/hpclang-pack.py"), "--help", env=env)
    archives[1].unlink()
    print(
        f"SDK distribution: {len(manifest['files'])} files, identical archives, extracted build input"
    )
    return archives[0]


def check_public_docs(package: Path) -> None:
    """Check the inline local links used by the installed Markdown guides."""
    docs = package / "docs"
    required = {
        "api-conventions.md",
        "aplet.md",
        "armtoolbox.md",
        "build-options.md",
        "cpp.md",
        "declarative-ui.md",
        "examples.md",
        "getting-started.md",
        "installation.md",
        "licensing.md",
        "memory.md",
        "migration.md",
        "notebook.md",
        "ports.md",
        "quick-start-zh.md",
        "services.md",
        "tone.md",
        "troubleshooting.md",
    }
    if not all((docs / name).is_file() for name in required):
        raise AssertionError("SDK is missing a public guide or licensing document")
    examples = package / "examples"
    if not (examples / "README.md").is_file():
        raise AssertionError("SDK is missing the examples catalog")
    checked = 0
    for page in sorted([*docs.glob("*.md"), *examples.rglob("*.md")]):
        source = page.read_text(encoding="utf-8")
        # Examples contain C++ subscripts/lambdas, not Markdown hyperlinks.
        source = re.sub(r"(?ms)^```[^\n]*\n.*?^```\s*$", "", source)
        source = re.sub(r"`+[^`\n]*`+", "code", source)
        for target in re.findall(r"\[[^\]\n]+\]\(([^)\n]+)\)", source):
            url = urlsplit(target.strip().strip("<>"))
            if url.scheme or url.netloc or not url.path:
                continue
            path = (page.parent / unquote(url.path)).resolve()
            exists = path.is_dir() if url.path.endswith("/") else path.is_file()
            if not path.is_relative_to(package.resolve()) or not exists:
                raise AssertionError(
                    f"Broken installed documentation link: {page.relative_to(package)} -> {target}"
                )
            checked += 1
    print(f"Installed SDK: public guides and {checked} local documentation links PASS")


def check_migration_tool(package: Path, work: Path, env: dict[str, str]) -> None:
    source = work / "migration input.cpp"
    original = (
        "#include <hpgcc49.h>\n"
        "void f(void) { gets(buffer); set_decimal_digits(2); }\n"
        "void g() { auto a = 1'000; gets(buffer); auto b = 2'000; }\n"
        "void h() { copy(ints(12, 10)); uints(34, 10); sys_bcd2str(0x1234); }\n"
        "void storage() { FSOpen(name, mode, &file); sat_dir_open(); }\n"
        "void audio() { kos_beep(880, 10, 0); kos_CheckBeepEnd(); }\n"
        "void addresses() { sys_map_v2p(pointer); sys_map_p2v(address); }\n"
        "void text() { hpg_draw_text(dynamic, 0, 0); hpg_draw_letter_on(g, ch, 0, 0); }\n"
        "void widgets() { win_text_get_text(w); win_choose_add(w, option); "
        "win_choose_add_with_label(w, option, label); win_choose_get_choice(w); }\n"
    )
    source.write_text(original)
    result = subprocess.run(
        [
            sys.executable,
            str(package / "tools/check-migration.py"),
            "--json",
            "--check",
            str(source),
        ],
        env=env,
        capture_output=True,
        text=True,
        check=False,
    )
    if result.returncode != 1:
        raise AssertionError(f"Migration checker did not request review: {result.stderr}")
    report = json.loads(result.stdout)
    if report["errors"] or [row["rule"] for row in report["findings"]] != [
        "HP006",
        "HP002",
        "HP007",
        "HP002",
        "HP008",
        "HP008",
        "HP008",
        "HP009",
        "HP010",
        "HP011",
        "HP011",
        "HP013",
        "HP013",
        "HP012",
        "HP012",
        "HP014",
        "HP015",
        "HP015",
        "HP015",
    ]:
        raise AssertionError(f"Unexpected migration findings: {report}")
    if source.read_text() != original:
        raise AssertionError("Migration checker modified its input")
    legacy = work / "legacy input.cpp"
    legacy_bytes = '// caf\u00e9\ngets(buffer);\nhpg_draw_text("caf\u00e9", 0, 0);\n'.encode(
        "cp1252"
    )
    legacy.write_bytes(legacy_bytes)
    result = subprocess.run(
        [
            sys.executable,
            str(package / "tools/check-migration.py"),
            "--json",
            "--check",
            "--encoding",
            "cp1252",
            str(legacy),
        ],
        env=env,
        capture_output=True,
        text=True,
        check=False,
    )
    if result.returncode != 1:
        raise AssertionError(f"Installed checker rejected legacy source: {result.stderr}")
    report = json.loads(result.stdout)
    if report["errors"] or [(r["rule"], r["line"], r["column"]) for r in report["findings"]] != [
        ("HP002", 2, 1),
        ("HP012", 3, 1),
    ]:
        raise AssertionError(f"Unexpected legacy-source findings: {report}")
    if legacy.read_bytes() != legacy_bytes:
        raise AssertionError("Migration checker modified legacy source bytes")
    tree = work / "migration source tree"
    (tree / "src").mkdir(parents=True)
    (tree / "src/main.c").write_text("gets(buffer);\n", encoding="utf-8")
    for name in (".git", "build", ".cache", "third_party"):
        excluded = tree / "src" / name
        excluded.mkdir()
        (excluded / "unreadable.c").write_bytes(b"\xff")
    explicit = tree / "src/build/manual.c"
    explicit.write_text("exit(0);\n", encoding="utf-8")
    # A Python audit hook observes the installed CLI's real directory I/O.
    # Filtering its final findings is insufficient: excluded trees must never
    # be entered, while an explicitly selected file remains reviewable.
    probe = (
        "import pathlib,runpy,sys\n"
        "def audit(event,args):\n"
        " if event == 'os.scandir' and pathlib.Path(args[0]).name in "
        "{'.git','build','.cache','third_party'}:\n"
        "  raise AssertionError('entered excluded directory: '+str(args[0]))\n"
        "sys.addaudithook(audit)\n"
        "sys.argv=sys.argv[1:]\n"
        "runpy.run_path(sys.argv[0],run_name='__main__')\n"
    )
    result = subprocess.run(
        [
            sys.executable,
            "-c",
            probe,
            str(package / "tools/check-migration.py"),
            "--json",
            "--check",
            str(tree),
            str(explicit),
        ],
        env=env,
        capture_output=True,
        text=True,
        check=False,
    )
    if result.returncode != 1 or result.stderr:
        raise AssertionError(
            f"Installed checker did not prune excluded directories: {result.stderr}"
        )
    report = json.loads(result.stdout)
    if (
        report["files"] != 2
        or report["errors"]
        or sorted(row["rule"] for row in report["findings"]) != ["HP002", "HP003"]
    ):
        raise AssertionError(f"Unexpected installed directory scan: {report}")
    print("Installed SDK: standalone migration checker PASS")


def check_interworking(package: Path, work: Path, env: dict[str, str]) -> None:
    """Check emitted ARMv4T returns, which newer CPU emulators may accept wrongly."""
    sources = {
        "runtime/bootstrap/sync.S": (
            "hpclang_mmu_sync",
            "hpclang_cache_clean",
            "hpclang_irq_save_disable",
            "hpclang_irq_restore",
        ),
        "runtime/bootstrap/enter.S": ("hpclang_enter",),
        "runtime/libc/kos-call.S": ("hpclang_kos_swi3", "hpclang_kos_sync3"),
    }
    for index, (source, symbols) in enumerate(sources.items()):
        obj = work / f"interworking-{index}.o"
        run(
            "clang",
            "--target=arm-none-eabi",
            "-march=armv4t",
            "-c",
            str(package / source),
            "-o",
            str(obj),
            env=env,
        )
        listing = subprocess.check_output(
            ["llvm-objdump", "-d", "--no-show-raw-insn", str(obj)], env=env, text=True
        )
        functions = re.split(r"^[0-9a-f]+ <([^>]+)>:\s*$", listing, flags=re.MULTILINE)
        bodies = dict(zip(functions[1::2], functions[2::2], strict=False))
        for symbol in symbols:
            body = bodies[symbol]
            if not re.search(r"\bbx\s+lr\b", body):
                raise AssertionError(f"{symbol}: missing ARMv4T interworking return")
            if re.search(r"\b(?:pop|ldm\w*)\s+[^\n]*\bpc\b|\b(?:ldr|mov)\s+pc\b", body):
                raise AssertionError(f"{symbol}: non-interworking PC load")
    print("Installed SDK: ARMv4T public assembly return checks PASS")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--output-archive", type=Path, help="save the verified SDK ZIP after all checks pass"
    )
    parser.add_argument(
        "--compare-source", type=Path, help="install the second archive from another checkout"
    )
    parser.add_argument("--aplet-tool", type=Path)
    parser.add_argument("--aplet-assets", type=Path)
    parser.add_argument(
        "--independent-notebooks",
        type=Path,
        help="export verified Notebook inputs and transfer checksums for ROM tests",
    )
    args = parser.parse_args()
    if args.independent_notebooks and not args.aplet_assets:
        parser.error("--independent-notebooks requires the Aplet tools and assets")
    if bool(args.aplet_tool) != bool(args.aplet_assets):
        parser.error("--aplet-tool and --aplet-assets must be provided together")
    root = Path(__file__).resolve().parents[2]
    verify_aplet = runpy.run_path(str(root / "tools/verify-hp39-aplet.py"))["verify"]
    toolchain = Path(os.environ["ATFE"])
    env = dict(os.environ, PATH=str(toolchain / "bin") + os.pathsep + os.environ["PATH"])
    with tempfile.TemporaryDirectory(prefix="hpclang sdk ") as temporary, ExitStack() as cleanup:
        work = Path(temporary)
        if args.independent_notebooks:
            export_dir = args.independent_notebooks.resolve()
            if export_dir.exists():
                parser.error(f"export directory already exists: {export_dir}")
            export_dir.parent.mkdir(parents=True, exist_ok=True)
            staging = cleanup.enter_context(tempfile.TemporaryDirectory(dir=export_dir.parent))
            notebooks = Path(staging) / "inputs"
        sdk = work / "relocated sdk"
        prefixes = [work / "first install", work / "second install"]
        sources = (root, args.compare_source.resolve() if args.compare_source else root)
        verified_archive = check_sdk_archive(sources, prefixes, sdk, work, env)
        package = sdk / "share/hpclang"
        check_public_headers(package, work, env)
        check_public_docs(package)
        check_migration_tool(package, work, env)
        check_interworking(package, work, env)
        application = work / "external application"
        shutil.copytree(package / "examples/hello", application)
        shutil.copytree(package / "examples/tone", application / "tone")
        shutil.copytree(package / "examples/checklist", application / "checklist")
        shutil.copytree(package / "examples/declarative-ui", application / "devices")
        shutil.copytree(package / "examples/declarative-ui-cpp", application / "counter")
        counter_cmake = application / "counter/CMakeLists.txt"
        counter_source = counter_cmake.read_text()
        launcher_call = "hpclang_target_launchers(declarative_ui_cpp "
        if counter_source.count(launcher_call) != 1:
            raise AssertionError("C++ counter launcher declaration changed")
        counter_cmake.write_text(
            counter_source.replace(
                launcher_call,
                launcher_call + "MIN_RW_BYTES 36864 MAX_RW_BYTES 36864 ",
            )
        )
        shutil.copytree(package / "examples/object-cpp", application / "objects")
        shutil.copytree(package / "examples/hpgcc-timer", application / "timer")
        shutil.copytree(package / "examples/timer-cpp", application / "timer-cpp")
        shutil.copytree(package / "examples/hpgcc-window", application / "window")
        shutil.copyfile(application / "window/main.c", application / "window.cpp")
        shutil.copytree(package / "examples/hpgcc-console", application / "console")
        shutil.copytree(package / "examples/notebook", application / "notebook")
        shutil.copyfile(root / "tests/sdk/numeric-input.cpp", application / "numeric-input.cpp")
        shutil.copyfile(root / "tests/sdk/library-file.cpp", application / "library-file.cpp")
        (application / "recovery.cpp").write_text(
            "#include <hpclang/port.h>\n"
            "int main() { return hpclang_port2_enroll() || hpclang_port2_unenroll(); }\n",
            encoding="utf-8",
        )
        for suffix in ("c", "cpp"):
            shutil.copyfile(
                root / "tests/sdk/formatted-input.c",
                application / f"formatted-input.{suffix}",
            )
            shutil.copyfile(root / "tests/sdk/sound.c", application / f"sound.{suffix}")
            shutil.copyfile(root / "tests/sdk/widget.c", application / f"widget.{suffix}")
        shutil.copytree(package / "examples/storage-cpp", application / "storage")
        with (application / "CMakeLists.txt").open("a") as source:
            source.write(
                "\nadd_subdirectory(counter)\nadd_subdirectory(objects)\nadd_subdirectory(timer)\n"
                "add_subdirectory(timer-cpp)\n"
                "add_subdirectory(notebook)\nadd_subdirectory(console)\nadd_subdirectory(devices)\n"
                "hpclang_add_application(library_file library-file.cpp)\n"
                "hpclang_add_application(numeric_input numeric-input.cpp)\n"
                "target_compile_features(numeric_input PRIVATE cxx_std_17)\n"
                "hpclang_target_launchers(numeric_input)\n"
                "hpclang_add_application(formatted_input_c formatted-input.c)\n"
                "hpclang_add_application(formatted_input_cpp formatted-input.cpp)\n"
                "hpclang_target_launchers(formatted_input_c)\n"
                "hpclang_target_launchers(formatted_input_cpp)\n"
                "hpclang_add_application(sound_c sound.c)\n"
                "hpclang_add_application(sound_cpp sound.cpp)\n"
                "hpclang_target_launchers(sound_c)\n"
                "hpclang_target_launchers(sound_cpp)\n"
                "add_subdirectory(tone)\n"
                "add_subdirectory(checklist)\n"
                "add_subdirectory(storage)\n"
                "add_subdirectory(window)\n"
                "hpclang_add_application(window_cpp window.cpp)\n"
                "target_compile_features(window_cpp PRIVATE cxx_std_23)\n"
                "hpclang_target_launchers(window_cpp)\n"
                "hpclang_add_application(widget_c widget.c)\n"
                "hpclang_add_application(widget_cpp widget.cpp)\n"
                "target_compile_features(widget_cpp PRIVATE cxx_std_23)\n"
                "hpclang_target_launchers(widget_c)\n"
                "hpclang_target_launchers(widget_cpp)\n"
                "hpclang_add_application(recovery_cpp recovery.cpp)\n"
                "hpclang_target_flash_recovery(recovery_cpp hp50g 1701)\n"
            )
        if args.aplet_tool:
            with (application / "CMakeLists.txt").open("a") as source:
                source.write("""
foreach(application IN ITEMS numeric_input formatted_input_c formatted_input_cpp sound_c sound_cpp window_cpp widget_c widget_cpp)
    foreach(model IN ITEMS hp39gplus hp39gs hp40gs)
        hpclang_target_aplet(${application} MODEL ${model} NAME "SDK example"
            AUTHOR hpclang TOOL "${APLET_TOOL}" ASSETS "${APLET_ASSETS}")
    endforeach()
endforeach()
""")
            for example_dir, target in (
                ("objects", "object_cpp"),
                ("storage", "storage_cpp"),
                ("timer", "hpgcc_timer"),
                ("timer-cpp", "timer_cpp"),
                ("console", "hpgcc_console"),
                ("notebook", "notebook"),
            ):
                with (application / example_dir / "CMakeLists.txt").open("a") as source:
                    source.write(
                        """
foreach(model IN ITEMS hp39gplus hp39gs hp40gs)
    hpclang_target_aplet(TARGET_NAME MODEL ${model} NAME "SDK example"
        AUTHOR hpclang TOOL "${APLET_TOOL}" ASSETS "${APLET_ASSETS}")
endforeach()
""".replace("TARGET_NAME", target)
                    )
        build = work / "build"
        configure_options = [
            "-DCMAKE_BUILD_TYPE=MinSizeRel",
            "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
            f"-DCMAKE_PREFIX_PATH={sdk}",
            f"-DCMAKE_TOOLCHAIN_FILE={package / 'cmake/toolchains/hpclang-armv4t.cmake'}",
            *(
                [
                    f"-DAPLET_TOOL={args.aplet_tool.resolve()}",
                    f"-DAPLET_ASSETS={args.aplet_assets.resolve()}",
                    f"-DHP39_APLET_ASSETS={args.aplet_assets.resolve()}",
                ]
                if args.aplet_tool
                else []
            ),
        ]
        run(
            "cmake",
            "-S",
            str(application),
            "-B",
            str(build),
            *configure_options,
            env=env,
        )
        run("cmake", "--build", str(build), "--parallel", "2", env=env)
        counter_args = (
            (build / "counter/declarative_ui_cpp-launchers.args").read_text().splitlines()
        )
        if counter_args[-4:] != ["--min-rw-bytes", "36864", "--max-rw-bytes", "36864"]:
            raise AssertionError("Relocated SDK lost the requested application RW limit")
        commands = json.loads((build / "compile_commands.json").read_text())
        for command in commands:
            serialized = json.dumps(command)
            for forbidden in map(str, (root, *prefixes)):
                if forbidden in serialized:
                    raise AssertionError(f"Nonrelocatable build dependency: {forbidden}")
        recovery = Path("recovery_cpp-recovery.hp")
        binding = Path("recovery_cpp-recovery/hpclang-recovery-binding.h")
        client = Path("recovery_cpp.hpc")
        header = (build / binding).read_text()
        pin = bytes(int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]{2})", header))
        if (
            "#define HPCLANG_RECOVERY_NUMBER 1701u" not in header
            or len(pin) != 48
            or not pin.startswith(b"HPCROOT1")
            or (build / recovery).read_bytes().count(pin) != 1
            or (build / client).read_bytes().count(pin) != 1
        ):
            raise AssertionError("Installed application and Stock service identities differ")
        reproducible_outputs = [client, recovery, binding]
        for name, output in (
            ("hello_c", build),
            ("hello_cpp", build),
            ("numeric_input", build),
            ("formatted_input_c", build),
            ("formatted_input_cpp", build),
            ("sound_c", build),
            ("sound_cpp", build),
            ("tone", build / "tone"),
            ("checklist", build / "checklist"),
            ("storage_cpp", build / "storage"),
            ("declarative_ui", build / "devices"),
            ("declarative_ui_cpp", build / "counter"),
            ("object_cpp", build / "objects"),
            ("hpgcc_timer", build / "timer"),
            ("timer_cpp", build / "timer-cpp"),
            ("hpgcc_window", build / "window"),
            ("window_cpp", build),
            ("widget_c", build),
            ("widget_cpp", build),
            ("hpgcc_console", build / "console"),
            ("notebook", build / "notebook"),
        ):
            reproducible_outputs.extend(
                (output / filename).relative_to(build)
                for filename in (f"{name}.hpc", f"{name}-launchers/memory.json")
            )
            elf = (output / f"{name}.elf").read_bytes()
            hpc = (output / f"{name}.hpc").read_bytes()
            if elf[:4] != b"\x7fELF" or int.from_bytes(elf[18:20], "little") != 40:
                raise AssertionError(f"{name}: expected an ARM ELF executable")
            if hpc[:4] != b"HPC1" or len(hpc) <= 64:
                raise AssertionError(f"{name}: expected a packaged HPC1 application")
            memory = json.loads((output / f"{name}-launchers/memory.json").read_text())
            if (
                memory["version"] != 1
                or memory["page_bytes"] != 4096
                or memory["application"]["image_bytes"] != len(hpc) - 16
                or memory["application"]["static_bytes"] != int.from_bytes(hpc[12:16], "little")
            ):
                raise AssertionError(f"{name}: memory report does not describe the application")
            ceiling = 36864 if name in ("declarative_ui", "declarative_ui_cpp") else None
            if memory["application"]["rw_ceiling_bytes"] != ceiling:
                raise AssertionError(f"{name}: memory report lost its configured RW ceiling")
            if memory["application"]["required_rw_bytes"] != ceiling:
                raise AssertionError(f"{name}: memory report lost its required RW size")
            if len(memory["models"]) != 6 or not memory["excludes"]:
                raise AssertionError(f"{name}: incomplete memory report scope")
            embedded = (output / f"{name}-launchers/objects/application.bin").read_bytes()
            restored = embedded
            if embedded[:4] == b"HPCZ":
                restored = b"HPC1" + embedded[4:16] + zlib.decompress(embedded[16:], wbits=-15)
            if restored != hpc:
                raise AssertionError(f"{name}: launcher image differs from public HPC1")
            if memory["serialized"]["hpc1_file_bytes"] != len(hpc) or memory["serialized"][
                "embedded_payload_bytes"
            ] != len(embedded):
                raise AssertionError(f"{name}: serialized application accounting mismatch")
            for model in (
                "hp39gplus",
                "hp39gs",
                "hp40gs",
                "hp48gii",
                "hp49gplus",
                "hp50g",
            ):
                launcher = output / f"{name}-launchers" / model
                reproducible_outputs.extend(
                    launcher.with_suffix(suffix).relative_to(build) for suffix in (".bin", ".hp")
                )
                binary = launcher.with_suffix(".bin").read_bytes()
                wrapped = launcher.with_suffix(".hp").read_bytes()
                sizes = memory["serialized"]["models"][model]
                if sizes != {
                    "launcher_bytes": len(binary),
                    "transfer_file_bytes": len(wrapped),
                    "native_object_nibbles": 2 * (len(wrapped) - 8),
                }:
                    raise AssertionError(f"{name}/{model}: serialized launcher accounting mismatch")
                if embedded not in binary or binary not in wrapped or wrapped[:8] != b"HPHP49-C":
                    raise AssertionError(
                        f"{name}/{model}: application missing from native launcher"
                    )
                bundle = output / f"{name}-aplet" / model
                if args.aplet_tool and model in ("hp39gplus", "hp39gs", "hp40gs"):
                    reproducible_outputs.extend(
                        (bundle / filename).relative_to(build)
                        for filename in (
                            "HPGCC000.000",
                            "HPCRESET.000",
                            "LIB275L.000",
                            "HP39DIR.000",
                            "HP39DIR.CUR",
                            "footprint.json",
                        )
                    )
                    aplet = (bundle / "HPGCC000.000").read_bytes()
                    title = APLET_NAMES.get(name, b"SDK example")
                    aplet_header = b"HP39BinB" + bytes([len(title)]) + title
                    verify_aplet(wrapped, aplet)
                    if not aplet.startswith(aplet_header):
                        raise AssertionError(f"{name}/{model}: invalid installable Aplet")
                    for asset in (
                        "HPCRESET.000",
                        "LIB275L.000",
                        "HP39DIR.000",
                        "HP39DIR.CUR",
                    ):
                        if not (bundle / asset).stat().st_size:
                            raise AssertionError(f"missing Aplet companion: {asset}")
                    footprint = json.loads((bundle / "footprint.json").read_text())
                    files = {
                        filename: (bundle / filename).stat().st_size
                        for filename in (
                            "HPGCC000.000",
                            "HPCRESET.000",
                            "LIB275L.000",
                            "HP39DIR.000",
                            "HP39DIR.CUR",
                        )
                    }
                    if (
                        footprint["version"] != 1
                        or footprint["input_launcher_file_bytes"] != len(wrapped)
                        or footprint["embedded_launcher_bytes"] != len(wrapped) - 8
                        or footprint["aplet_file_bytes"] != len(aplet)
                        or footprint["aplet_non_launcher_bytes"] != len(aplet) - len(wrapped) + 8
                        or footprint["files"] != files
                        or footprint["bundle_file_bytes"] != sum(files.values())
                        or not footprint["excludes"]
                    ):
                        raise AssertionError(f"{name}/{model}: Aplet footprint accounting mismatch")
                elif bundle.exists():
                    raise AssertionError(f"{name}/{model}: unexpected Aplet")
        # Clean builds in distinct source/output directories must publish the
        # same resources. CMake caches, debug/ELF metadata and dependency files
        # are not portable release artifacts and are deliberately excluded.
        for directory in build.rglob("hpclang-fonts"):
            reproducible_outputs.extend(
                path.relative_to(build)
                for path in directory.rglob("*")
                if path.is_file() and path.suffix in (".c", ".h")
            )
        if not any("hpclang-fonts" in path.parts for path in reproducible_outputs):
            raise AssertionError("No generated font resources in reproducibility gate")
        repeated_source = work / "second source directory"
        repeated_build = work / "second clean build"
        shutil.copytree(application, repeated_source)
        run(
            "cmake",
            "-S",
            str(repeated_source),
            "-B",
            str(repeated_build),
            *configure_options,
            env=env,
        )
        run("cmake", "--build", str(repeated_build), "--parallel", "2", env=env)
        for relative in reproducible_outputs:
            if (build / relative).read_bytes() != (repeated_build / relative).read_bytes():
                raise AssertionError(f"Nonreproducible installed SDK output: {relative}")
        print(f"Installed SDK: {len(reproducible_outputs)} release outputs byte-identical PASS")
        # Follow the first-app tutorial in the copy after comparing clean builds.
        check_hello_glyphs(repeated_build, "Hello C", env)
        greeting = repeated_source / "main.c"
        greeting.write_text(
            greeting.read_text(encoding="utf-8").replace('"Hello C"', '"Hello HP"'),
            encoding="utf-8",
        )
        run("cmake", "--build", repeated_build, "--target", "hello_c_hpc", "hello_cpp_hpc", env=env)
        check_hello_glyphs(repeated_build, "Hello HP", env)
        if filecmp.cmp(build / "hello_c.hpc", repeated_build / "hello_c.hpc", shallow=False):
            raise AssertionError("Editing the C greeting did not update the C application")
        if not filecmp.cmp(
            build / "hello_cpp.hpc", repeated_build / "hello_cpp.hpc", shallow=False
        ):
            raise AssertionError("Changing the C greeting changed the C++ application")
        print("Installed SDK: independent Hello fonts after editing the C greeting PASS")

        # A missing declared output must be regenerated without touching source.
        missing = [
            build / "hello_c-launchers/hp50g.hp",
            build / "hello_cpp-launchers/memory.json",
            build / recovery,
            build / binding,
        ]
        if args.aplet_tool:
            missing.append(build / "hello_cpp-aplet/hp39gs/HPCRESET.000")
            missing.append(build / "hello_c-aplet/hp40gs/footprint.json")
        for path in missing:
            path.unlink()
        run("cmake", "--build", str(build), "--parallel", "2", env=env)
        for path in missing:
            if not path.is_file():
                raise AssertionError(f"incremental build did not restore {path.name}")
        # Exercise all model selectors from the relocated SDK. Each build keeps
        # the same notebook source and packages only its matching launcher.
        for model in ("hp39gplus", "hp39gs", "hp40gs", "hp48gii", "hp49gplus", "hp50g"):
            selected = work / f"model-{model}"
            selected_source = work / f"model-{model}-source"
            shutil.copytree(package / "examples/notebook", selected_source)
            aplet_options = []
            if model in ("hp49gplus", "hp50g"):
                shutil.copytree(package / "examples/port1-install", selected_source / "port1")
                with (selected_source / "CMakeLists.txt").open("a") as source:
                    source.write("\nadd_subdirectory(port1)\n")
            if args.aplet_tool and model in ("hp39gplus", "hp39gs", "hp40gs"):
                with (selected_source / "CMakeLists.txt").open("a") as source:
                    source.write(
                        "\nhpclang_target_aplet(notebook MODEL ${HPCLANG_BUILD_MODEL}"
                        ' NAME "SDK example" AUTHOR hpclang'
                        ' ASSETS "${APLET_ASSETS}")\n'
                    )
                aplet_options = [
                    f"-DAPLET_ASSETS={args.aplet_assets.resolve()}",
                    f"-DHPCLANG_NOTEBOOK_APLET_ASSETS={args.aplet_assets.resolve()}",
                ]
            run(
                "cmake",
                "-S",
                str(selected_source),
                "-B",
                str(selected),
                "-DCMAKE_BUILD_TYPE=MinSizeRel",
                f"-DHPCLANG_BUILD_MODEL={model}",
                f"-DCMAKE_PREFIX_PATH={sdk}",
                f"-DCMAKE_TOOLCHAIN_FILE={package / 'cmake/toolchains/hpclang-armv4t.cmake'}",
                *aplet_options,
                env=env,
            )
            run("cmake", "--build", str(selected), "--parallel", "2", env=env)
            launchers = selected / "notebook-launchers"
            if {p.stem for p in launchers.glob("*.hp")} != {model}:
                raise AssertionError(f"{model}: model build packaged other calculators")
            if (
                model == "hp39gplus"
                and (selected / "notebook.hpc").stat().st_size
                >= (build / "notebook/notebook.hpc").stat().st_size
            ):
                raise AssertionError("HP39 specialization did not reduce notebook code size")
            # Model specialization changes code generation and packaging. The
            # universal comparison above does not cover these release files.
            repeated_source = work / f"model-{model}-second-source"
            repeated = work / f"model-{model}-second-build"
            shutil.copytree(selected_source, repeated_source)
            run(
                "cmake",
                "-S",
                str(repeated_source),
                "-B",
                str(repeated),
                "-DCMAKE_BUILD_TYPE=MinSizeRel",
                f"-DHPCLANG_BUILD_MODEL={model}",
                f"-DCMAKE_PREFIX_PATH={sdk}",
                f"-DCMAKE_TOOLCHAIN_FILE={package / 'cmake/toolchains/hpclang-armv4t.cmake'}",
                *aplet_options,
                env=env,
            )
            run("cmake", "--build", str(repeated), "--parallel", "2", env=env)
            if {p.stem for p in (repeated / "notebook-launchers").glob("*.hp")} != {model}:
                raise AssertionError(f"{model}: repeated build packaged other calculators")
            outputs = {
                Path("notebook.hpc"),
                Path("notebook-launchers") / f"{model}.hp",
                Path("notebook-launchers/memory.json"),
            }
            transfers: tuple[Path, ...] = ()
            if model == "hp48gii":
                for directory in (selected, repeated):
                    run(
                        "cmake",
                        "--build",
                        str(directory),
                        "--target",
                        "notebook_independent_program",
                        "notebook_independent_port0_program",
                        env=env,
                    )
                transfers = (Path("notebook-independent.hp"), Path("notebook-independent-port0.hp"))
            if model in ("hp49gplus", "hp50g"):
                outputs.add(Path("notebook_port1.hpc"))
                for target in ("port1_install", "port1_native", "port1_remove"):
                    installer = Path(f"port1/{target}-launchers")
                    outputs.update(
                        (
                            Path(f"port1/{target}.hpc"),
                            installer / f"{model}.hp",
                            installer / "memory.json",
                        )
                    )
                    for directory in (selected, repeated):
                        if {p.stem for p in (directory / installer).glob("*.hp")} != {model}:
                            raise AssertionError(f"{model}: unexpected {target} launchers")
                for directory in (selected, repeated):
                    run(
                        "cmake",
                        "--build",
                        str(directory),
                        "--target",
                        "notebook_independent_program",
                        env=env,
                    )
                transfers = tuple(
                    Path("notebook-independent") / name
                    for name in ("USER.HP", "COPY.HP", "DATA.HP")
                )
            if aplet_options:
                for directory in (selected, repeated):
                    run(
                        "cmake",
                        "--build",
                        str(directory),
                        "--target",
                        "notebook_independent_aplet",
                        env=env,
                    )
                independent = Path("independent-aplet")
                independent_files = {"HPGCC000.000", "HP39DIR.000", "HP39DIR.CUR", "HPCRESET.000"}
                # Recover a missing companion before comparing the two transfer sets.
                (selected / independent / "HPCRESET.000").unlink()
                run(
                    "cmake",
                    "--build",
                    str(selected),
                    "--target",
                    "notebook_independent_aplet",
                    env=env,
                )
                for directory in (selected, repeated):
                    if {p.name for p in (directory / independent).iterdir()} != independent_files:
                        raise AssertionError("unexpected independent Notebook transfer set")
                transfers = tuple(independent / name for name in sorted(independent_files))
                entry = Path("CMakeFiles/notebook-independent/entry")
                outputs.add(entry / "probe.bin")
                bundle = Path("notebook-aplet") / model
                aplet_files = (
                    "HPGCC000.000",
                    "HPCRESET.000",
                    "LIB275L.000",
                    "HP39DIR.000",
                    "HP39DIR.CUR",
                )
                outputs.update(bundle / name for name in (*aplet_files, "footprint.json"))
                reference = work / f"historical-aplet-{model}"
                run(
                    sys.executable,
                    str(package / "tools/package-aplet.py"),
                    str(launchers / f"{model}.hp"),
                    str(reference),
                    "--tool",
                    str(args.aplet_tool.resolve()),
                    "--assets",
                    str(args.aplet_assets.resolve()),
                    "--name",
                    "SDK example",
                    env=env,
                )
                for name in (*aplet_files, "footprint.json"):
                    if (selected / bundle / name).read_bytes() != (reference / name).read_bytes():
                        raise AssertionError(f"{model}: historical Aplet mismatch in {name}")
                for directory in (selected, repeated):
                    wrapped = (directory / "notebook-launchers" / f"{model}.hp").read_bytes()
                    aplet = (directory / bundle / "HPGCC000.000").read_bytes()
                    verify_aplet(wrapped, aplet)
                    if not aplet.startswith(b"HP39BinB\x0bSDK example"):
                        raise AssertionError(
                            f"{model}: specialized Aplet launcher identity mismatch"
                        )
                    sizes = {
                        name: (directory / bundle / name).stat().st_size for name in aplet_files
                    }
                    footprint = json.loads((directory / bundle / "footprint.json").read_text())
                    if (
                        not all(sizes.values())
                        or footprint["version"] != 1
                        or footprint["files"] != sizes
                        or footprint["input_launcher_file_bytes"] != len(wrapped)
                        or footprint["embedded_launcher_bytes"] != len(wrapped) - 8
                        or footprint["aplet_file_bytes"] != len(aplet)
                        or footprint["aplet_non_launcher_bytes"] != len(aplet) - len(wrapped) + 8
                        or footprint["bundle_file_bytes"] != sum(sizes.values())
                        or not footprint["excludes"]
                    ):
                        raise AssertionError(f"{model}: specialized Aplet footprint mismatch")
            font_sets = [
                {
                    p.relative_to(directory)
                    for p in directory.rglob("*")
                    if p.is_file() and "hpclang-fonts" in p.parts and p.suffix in (".c", ".h")
                }
                for directory in (selected, repeated)
            ]
            if not font_sets[0] or font_sets[0] != font_sets[1]:
                raise AssertionError(f"{model}: generated font output sets differ or are empty")
            for relative in sorted(outputs | set(transfers) | font_sets[0]):
                if (selected / relative).read_bytes() != (repeated / relative).read_bytes():
                    raise AssertionError(f"{model}: nonreproducible release output {relative}")
            if args.independent_notebooks and transfers:
                destination = notebooks / model
                destination.mkdir(parents=True)
                (destination / "transfer.sha256").write_text(
                    "".join(
                        f"{hashlib.sha256((selected / path).read_bytes()).hexdigest()}  {path.name}\n"
                        for path in transfers
                    ),
                    encoding="ascii",
                )
            if model in ("hp49gplus", "hp50g"):
                check_notebook_port1_data(selected, 0)
                # Reconfigure in place for an occupied Port and check the actual transfer.
                offset = 9061 if model == "hp50g" else 9044
                run(
                    "cmake",
                    "-S",
                    str(selected_source),
                    "-B",
                    str(selected),
                    f"-DHPCLANG_NOTEBOOK_PORT1_OFFSET={offset}",
                    env=env,
                )
                run(
                    "cmake",
                    "--build",
                    str(selected),
                    "--target",
                    "notebook_independent_program",
                    env=env,
                )
                check_notebook_port1_data(selected, offset)
                transfer = Path("notebook-independent")
                adjusted = work / f"{model}-occupied.HP"
                run(
                    sys.executable,
                    str(package / "examples/notebook/prepare-port1.py"),
                    str(repeated / transfer / "DATA.HP"),
                    str(adjusted),
                    "--offset",
                    str(offset),
                    env=env,
                )
                measured = work / f"{model}-measured.HP"
                run(
                    sys.executable,
                    str(package / "examples/notebook/prepare-port1.py"),
                    str(repeated / transfer / "DATA.HP"),
                    str(measured),
                    "--backup",
                    "NBPAD",
                    "4513.5" if model == "hp50g" else "4505",
                    env=env,
                )
                if measured.read_bytes() != adjusted.read_bytes():
                    raise AssertionError(f"{model}: measured backup layout differs from SDK offset")
                conflict = work / f"{model}-conflict.HP"
                for second_name, reason in (
                    ("NBLSE", "already contains NBLSE"),
                    ("NBPAD", "NBPAD: duplicate backup name"),
                ):
                    refused = subprocess.run(
                        [
                            sys.executable,
                            package / "examples/notebook/prepare-port1.py",
                            repeated / transfer / "DATA.HP",
                            conflict,
                            "--backup",
                            "NBPAD",
                            "4505",
                            "--backup",
                            second_name,
                            "10",
                        ],
                        env=env,
                        capture_output=True,
                        text=True,
                        check=False,
                    )
                    if refused.returncode != 1 or reason not in refused.stderr or conflict.exists():
                        raise AssertionError(
                            f"{model}: accepted invalid backup list or unexpected diagnostic: {refused.stderr}"
                        )
                for name in ("DATA.HP", "USER.HP", "COPY.HP"):
                    prepared = adjusted if name == "DATA.HP" else repeated / transfer / name
                    if prepared.read_bytes() != (selected / transfer / name).read_bytes():
                        raise AssertionError(f"{model}: prepared download differs in {name}")
                # A page-aligned image ending at the bank boundary leaves no trailer space.
                image_path = selected / "notebook_port1.hpc"
                pages = (image_path.stat().st_size - 16 + 4095) // 4096
                no_trailer = (32 - pages) * 8192 - 34
                output = selected / "overflow"
                refused = subprocess.run(
                    [
                        sys.executable,
                        package / "tools/experimental/independent-notebook/build.py",
                        "--model",
                        model,
                        "--toolchain",
                        toolchain / "bin",
                        "--notebook",
                        image_path,
                        "--port1-offset",
                        str(no_trailer),
                        "--output",
                        output,
                    ],
                    env=env,
                    capture_output=True,
                    text=True,
                    check=False,
                )
                if (
                    refused.returncode != 2
                    or "page-aligned image" not in refused.stderr
                    or output.exists()
                ):
                    raise AssertionError(f"{model}: Port 1 trailer overflow was not rejected")
            if args.independent_notebooks and aplet_options:
                destination = notebooks / model
                shutil.copyfile(selected / "notebook.hpc", destination / "notebook.hpc")
                shutil.copytree(selected / "independent-aplet", destination / "independent-aplet")
                probe = destination / "independent-entry"
                probe.mkdir()
                for name in ("metadata.json", "probe.bin", "build.json"):
                    shutil.copyfile(selected / entry / name, probe / name)
            # Keep the installed SDK for subsequent models; completed build
            # trees are temporary and no longer needed after byte comparison.
            shutil.rmtree(selected)
            shutil.rmtree(repeated)
            shutil.rmtree(repeated_source)
            shutil.rmtree(selected_source)
        print("Installed SDK: all six model-specific notebook builds PASS")
        print("Installed SDK: all six model-specific release outputs byte-identical PASS")
        rejected = work / "rejected model application"
        shutil.copytree(package / "examples/notebook", rejected)
        cmake_file = rejected / "CMakeLists.txt"
        cmake_file.write_text(
            cmake_file.read_text().replace(
                "hpclang_target_launchers(notebook)",
                "hpclang_target_launchers(notebook MODELS hp50g)",
            )
        )
        for model, diagnostic in (
            ("unknown", "Unsupported HPCLANG_BUILD_MODEL"),
            ("hp39gplus", "does not match HPCLANG_BUILD_MODEL"),
        ):
            result = subprocess.run(
                [
                    "cmake",
                    "-S",
                    str(rejected),
                    "-B",
                    str(work / f"reject-{model}"),
                    f"-DHPCLANG_BUILD_MODEL={model}",
                    f"-DCMAKE_PREFIX_PATH={sdk}",
                    f"-DCMAKE_TOOLCHAIN_FILE={package / 'cmake/toolchains/hpclang-armv4t.cmake'}",
                ],
                env=env,
                capture_output=True,
                text=True,
                check=False,
            )
            if result.returncode == 0 or diagnostic not in result.stdout + result.stderr:
                raise AssertionError(f"Model configuration did not reject {model}: {result}")
        if args.independent_notebooks:
            notebooks.rename(export_dir)
        if args.output_archive:
            destination = args.output_archive
            destination.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.TemporaryDirectory(dir=destination.parent) as staging_dir:
                staged = Path(staging_dir) / "sdk.zip"
                shutil.copyfile(verified_archive, staged)
                staged.replace(destination)
        print("Installed SDK: C/C++, fonts, HPC1, six-model launchers and relocation PASS")
        if args.aplet_tool:
            print("Installed SDK: HP39g+/HP39gs/HP40gs C/C++ Aplet packaging PASS")


if __name__ == "__main__":
    main()
