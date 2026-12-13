"""Build calculator test payloads with the same inputs locally and in CI."""

from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
import tempfile
from collections.abc import Iterator, Mapping
from contextlib import contextmanager
from dataclasses import dataclass
from pathlib import Path

from e2e.target_matrix import targets

ROOT = Path(__file__).resolve().parents[2]
E2E = ROOT / "tests/e2e"
CORE = {
    "runtime": ("-DHPCLANG_E2E_KEYBOARD=ON",),
    "storage": ("-DHPCLANG_E2E_STORAGE=ON",),
    "hardware": (),
}
WINDOW = {"hpgcc-window": 1, "hpgcc-window-dialogs": 2}
SOUND = {"system-services-exit": "exit", "system-services-immediate": "_Exit"}
OBJECTS = {"object-mutation", "object-composite", "object-catalog"}
STANDARD = {
    "system-services",
    "hpgcc-system",
    "hpgcc-console",
    "hpgcc-format",
    "display",
    "ui",
    "notebook",
    "notebook-entry",
    "notebook-backup",
    "notebook-export",
    "port-flash",
    "port-flash-backup",
    "port-flash-remove",
    "port-flash-replace",
    "port-library",
    "code-relocation",
    "object-basics",
    "sd-media-manual",
}
CONTRACTS = ("stock-setup", "stock-lifecycle", "stock-media")
PRODUCTS = ("e2e.elf", "e2e.hpc", "e2e.result-address")


@dataclass(frozen=True)
class Application:
    source: Path
    target: str
    elf: str
    flags: tuple[str, ...] = ()


def application(
    mode: str, family: str, env: Mapping[str, str], shard: tuple[int, int] | None = None
) -> Application:
    if mode in CORE:
        return Application(E2E, "hpclang_e2e", "hpclang-e2e.elf", CORE[mode])
    flags: tuple[str, ...]
    options: tuple[str, ...]
    if mode in ("font-gallery", "font-gallery-stock"):
        if mode == "font-gallery":
            if shard is None:
                raise ValueError("Direct Gallery needs a shard index and count")
            index, count = shard
            flags = (
                "-DHPCLANG_GALLERY_PROFILE=full",
                "-DHPCLANG_GALLERY_KEY_HANDSHAKE=ON",
                f"-DHPCLANG_GALLERY_SHARD_INDEX={index}",
                f"-DHPCLANG_GALLERY_SHARD_COUNT={count}",
            )
        else:
            flags = ("-DHPCLANG_GALLERY_PROFILE=stock-smoke",)
        return Application(
            E2E / "font-gallery", "hpclang_font_gallery", "hpclang-font-gallery.elf", flags
        )

    if mode in WINDOW:
        # Split fixtures so the HP 39/40 Stock heap can hold both DMA surfaces.
        project = "hpgcc-window"
        options = (f"-DHPCLANG_WINDOW_GROUP={WINDOW[mode]}",)
    elif mode == "system-services" or mode in SOUND:
        project = "system-services"
        policy = SOUND.get(mode, env.get("HPCLANG_E2E_SOUND_EXIT") or "blocking")
        options = (f"-DHPCLANG_E2E_SOUND_EXIT={policy}",)
    elif mode in OBJECTS:
        project = mode
        options = (f"-DHPCLANG_E2E_FAMILY={family}",)
    elif mode in STANDARD:
        project = mode
        options = ()
    else:
        raise ValueError(f"Unsupported E2E suite {mode!r}")
    return Application(
        E2E / project,
        "hpclang_" + project.replace("-", "_") + "_e2e",
        f"hpclang-{project}-e2e.elf",
        options,
    )


def gallery_shards(env: Mapping[str, str]) -> tuple[int | None, int]:
    raw_index = env.get("HPCLANG_GALLERY_SHARD_INDEX")
    raw_count = env.get("HPCLANG_GALLERY_SHARD_COUNT") or ("20" if raw_index is None else "1")
    if not re.fullmatch("[1-9][0-9]*", raw_count):
        raise ValueError("HPCLANG_GALLERY_SHARD_COUNT must be a positive integer")
    count = int(raw_count)
    if raw_index is None:
        return None, count
    if not re.fullmatch("[0-9]+", raw_index) or int(raw_index) >= count:
        raise ValueError("HPCLANG_GALLERY_SHARD_INDEX must be in the selected bundle")
    return int(raw_index), count


@contextmanager
def output_directory(path: Path) -> Iterator[Path]:
    """Replace only a recognized E2E build and restore it if rebuilding fails."""
    out = path.resolve()
    if path.is_symlink() or out in (ROOT, ROOT / "build", Path.cwd()) or out in ROOT.parents:
        raise ValueError(f"Choose a dedicated E2E output directory, got {path}")
    if out.exists() and any(out.iterdir()):
        known = {
            "launchers",
            "cmake",
            "stock-fixtures",
            "e2e.gallery-shard",
            "e2e.gallery-shards.txt",
            "e2e.size.txt",
            *PRODUCTS,
            *("e2e." + name + ".json" for name in CONTRACTS),
        }
        if (
            any(p.name not in known or p.is_symlink() for p in out.iterdir())
            or not all((out / name).is_file() for name in PRODUCTS)
            or not (out / "launchers").is_dir()
        ):
            raise ValueError(f"Refusing to replace unrelated files in {out}")
        with (out / "e2e.hpc").open("rb") as file:
            if file.read(4) != b"HPC1":
                raise ValueError(f"Missing HPC1 signature in {out}")
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".hpclang-e2e-", dir=out.parent) as temp:
        previous = Path(temp) / "previous"
        if out.exists():
            out.rename(previous)
        try:
            out.mkdir()
            (out / "launchers").mkdir()
            yield out
        except BaseException:
            if out.exists():
                out.rename(Path(temp) / "incomplete")
            if previous.exists():
                previous.rename(out)
            raise


def result_address(symbols: str, table: str) -> str:
    """Accept strong or LTO-preserved weak startup definitions."""
    records = [line.split() for line in symbols.splitlines() if len(line.split()) == 3]
    if not any(kind in {"W", "T"} and name == "hpclang_start" for _, kind, name in records):
        raise ValueError("Missing hpclang_start definition")
    addresses = [address for address, _, name in records if name == "hpclang_e2e_result"]
    if len(addresses) != 1 or not re.fullmatch("[a-fA-F0-9]+", addresses[0]):
        raise ValueError("Expected one defined hpclang_e2e_result address")
    if re.search(r"\bGLOBAL\b.*\bUND\b", table):
        raise ValueError("Unexpected undefined global symbol in the E2E application")
    return "0x" + addresses[0]


@dataclass(frozen=True)
class Build:
    suite: str
    atfe: Path
    models: tuple[str, ...]
    family: str = "all"
    model: str = "universal"
    jobs: int = 2

    def payload(self, out: Path, shard: tuple[int, int] | None = None) -> None:
        app = application(self.suite, self.family, os.environ, shard)
        tool_bin = self.atfe / "bin"
        env = {**os.environ, "PATH": str(tool_bin) + os.pathsep + os.environ["PATH"]}
        cmake = out / "cmake"
        subprocess.run(
            [
                "cmake",
                "-S",
                app.source,
                "-B",
                cmake,
                f"-DCMAKE_TOOLCHAIN_FILE={ROOT / 'cmake/toolchains/hpclang-armv4t.cmake'}",
                f"-DHPCLANG_ROOT={ROOT}",
                "-DCMAKE_POLICY_DEFAULT_CMP0144=NEW",
                "-DCMAKE_BUILD_TYPE=MinSizeRel",
                f"-DHPCLANG_BUILD_MODEL={self.model}",
                *app.flags,
            ],
            env=env,
            check=True,
        )
        subprocess.run(
            ["cmake", "--build", cmake, "--target", app.target, "--parallel", str(self.jobs)],
            env=env,
            check=True,
        )
        elf, hpc = out / "e2e.elf", out / "e2e.hpc"
        shutil.copy(cmake / app.elf, elf)
        subprocess.run([sys.executable, ROOT / "tools/hpclang-pack.py", elf, hpc], check=True)
        if self.suite in WINDOW and hpc.stat().st_size > 16 + 16 * 4096:
            raise ValueError("Window fixture exceeds 16 code pages")
        address = result_address(
            subprocess.check_output([tool_bin / "llvm-nm", "-n", elf], text=True),
            subprocess.check_output([tool_bin / "llvm-readelf", "-Ws", elf], text=True),
        )
        (out / "e2e.result-address").write_text(address + "\n", encoding="ascii")
        launchers = out / "launchers"
        options = []
        extra = cmake / (app.target + "-launchers.args")
        if extra.is_file():
            options.append("@" + str(extra))
        if shard is not None:
            options.append("--raw-only")
        if self.suite == "runtime":
            options.append("--hp39-armsys-probe")
        subprocess.run(
            [
                sys.executable,
                ROOT / "tools/build-launchers.py",
                hpc,
                launchers,
                "--tool-bin",
                tool_bin,
                *options,
                "--models",
                *self.models,
            ],
            check=True,
        )
        if shard is not None:
            # The Direct frontend reserves three pages around the stage0 image.
            for launcher in launchers.glob("*.bin"):
                if launcher.stat().st_size > (224 - 3) * 4096:
                    raise ValueError(f"{launcher.name} exceeds the Direct Gallery injection window")
            (out / "e2e.gallery-shard").write_text(
                f"index={shard[0]}\ncount={shard[1]}\n", encoding="ascii"
            )
        if self.suite == "object-mutation":
            subprocess.run(
                [sys.executable, E2E / self.suite / "mutation_fixtures.py", out / "stock-fixtures"],
                check=True,
            )
        for name in CONTRACTS:
            contract = E2E / self.suite / (name + ".json")
            if contract.is_file():
                shutil.copy(contract, out / ("e2e." + contract.name))

    def gallery(self, out: Path, count: int) -> None:
        """Collect launchers in shard order and retain the largest HPC1 image."""
        largest = -1
        expected = None
        manifest = []
        for index in range(count):
            tag = f"{index:02d}"
            with tempfile.TemporaryDirectory(prefix=f".shard-{tag}-", dir=out) as temp:
                partial = Path(temp)
                (partial / "launchers").mkdir()
                self.payload(partial, (index, count))
                address = (partial / "e2e.result-address").read_text().strip()
                if expected is not None and address != expected:
                    raise ValueError(f"Gallery result address changed from {expected} to {address}")
                expected = address
                for model in self.models:
                    shutil.copy(
                        partial / f"launchers/{model}.bin",
                        out / f"launchers/{model}-shard-{tag}.bin",
                    )
                size = (partial / "e2e.hpc").stat().st_size
                if size > largest:
                    largest = size
                    for product in PRODUCTS:
                        shutil.copy(partial / product, out / product)
                manifest.append(f"{tag} {size} {address}\n")
        (out / "e2e.gallery-shards.txt").write_text("".join(manifest), encoding="ascii")


def build(
    suite: str,
    output: Path,
    atfe: Path,
    family: str = "all",
    model: str = "universal",
    jobs: int = 2,
) -> None:
    index, count = gallery_shards(os.environ) if suite == "font-gallery" else (None, 1)
    selected = targets(
        E2E / "targets",
        "build" if model == "universal" else "direct",
        None if family == "all" else family,
        None if model == "universal" else model,
    )
    plan = Build(suite, atfe, tuple(row["target"] for row in selected), family, model, jobs)
    # Validate the suite before resolving a user-supplied destination.
    if suite != "font-gallery":
        application(suite, family, os.environ)
    with output_directory(output) as out:
        if suite == "font-gallery" and index is None:
            plan.gallery(out, count)
        else:
            plan.payload(out, None if index is None else (index, count))
    print(f"Built {suite} for {', '.join(plan.models)} in {out}", flush=True)
