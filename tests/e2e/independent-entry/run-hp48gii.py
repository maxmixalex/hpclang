"""Boot HP48gII Stock from NOR, transfer the independent entry and verify its return."""

from __future__ import annotations

import argparse
import json
import runpy
import subprocess
import sys
import tempfile
from configparser import ConfigParser
from pathlib import Path
from types import SimpleNamespace

HERE = Path(__file__).resolve().parent
E2E = HERE.parent
sys.path.insert(0, str(E2E / "port-recovery"))
from recovery_verify import home_string
from run import completed, emulator, transfer


def check_restored_clock(snapshot: Path, phase: Path) -> None:
    """Compare x50ng's initial peripheral clock with the saved HP48gII registers."""
    config = ConfigParser(interpolation=None)
    config.read(snapshot / "state")
    power = config["s3c2410-power"]
    slow = int(power["CLKSLOW"], 0)
    divider = int(power["CLKDIVN"], 0)
    # The 12 MHz crystal drives either slow mode or the main PLL. Each
    # enabled bus divider halves the clock supplied to the timers.
    if slow & 0x10:
        fclk = 12_000_000 // max(1, 2 * (slow & 7))
    else:
        pll = int(power["MPLLCON"], 0)
        m = ((pll >> 12) & 255) + 8
        p = ((pll >> 4) & 63) + 2
        fclk = 12_000_000 * m // (p << (pll & 3))
    expected = fclk >> (divider & 3).bit_count()
    actual = json.loads((phase / "stock.json").read_text()).get("initial_pclk_hz")
    if actual != expected:
        raise ValueError(f"{phase.name} restored PCLK {actual} Hz, expected {expected} Hz")


def check_editor(
    phase: Path,
    initial: str,
    *,
    repeat_save: bool = False,
    restore_backup: bool = False,
    read_only_save: bool = False,
) -> None:
    ui = runpy.run_path(str(E2E / "notebook/verify.py"))
    font = ui["font_rows"](E2E.parents[1] / "runtime/fonts/generated/newrpl_6a.S")
    frames = [("editor", initial, True), ("typed", initial + "20", True)]
    if read_only_save:
        frames.append(("read-only-save", initial, False))
    if repeat_save:
        frames.extend(
            [
                ("first-save", initial + "20", False),
                ("unchanged-save", initial + "20", False),
                ("second-save", initial + "202", False),
            ]
        )
    if restore_backup:
        frames.extend([("restored", initial, False), ("restored-save", initial, False)])
    for name, text, focused in frames:
        path = phase / f"stock-{name}.pgm"
        magic, dims, limit, pixels = path.read_bytes().split(b"\n", 3)
        width, height = map(int, dims.split())
        if (
            magic != b"P5"
            or limit != b"255"
            or width not in (131, 132)
            or height != 64
            or len(pixels) != width * height
        ):
            raise ValueError(f"unexpected HP48gII display capture: {path}")
        pixels = b"".join(pixels[row * width : row * width + 131] for row in range(height))
        if name in ("restored", "restored-save"):
            # The scroll offset depends on the focus path. Both complete lines
            # must be adjacent in the same frame, wherever the editor settled.
            status = "Restored; Save to keep here" if name == "restored" else "Saved; exit normally"
            note_line = ui["line_pixels"](font, text)
            status_line = ui["line_pixels"](font, status)
            if not any(
                pixels[y * 131 : (y + 6) * 131] == note_line
                and pixels[(y + 8) * 131 : (y + 14) * 131] == status_line
                for y in range(height - 13)
            ):
                raise ValueError(f"{path}: missing note {text!r} with status {status!r}")
        else:
            ui["check_line"](pixels, font, 0, "Notebook", path)
            ui["check_line"](pixels, font, 24, text, path, focused=focused)
            if not focused:
                status = (
                    "Save: not supported here"
                    if name == "read-only-save"
                    else "Saved; exit normally"
                )
                ui["check_line"](pixels, font, 32, status, path)
    returned = (phase / "stock-returned.pgm").read_bytes()
    if returned != (phase / "stock-checkpoint.pgm").read_bytes():
        raise ValueError("Stock display did not settle after Notebook exit")


def restore_actions(out: Path) -> str:
    ui = runpy.run_path(str(E2E / "notebook/verify.py"))
    font = ui["font_rows"](E2E.parents[1] / "runtime/fonts/generated/newrpl_6a.S")
    # Seek the actual focused control before confirming. An arrow key that
    # repeats during redraw must never turn the following Enter into Exit.
    for filename, label in (("restore", "Port 0 restore"), ("save", "Save")):
        button = ui["line_pixels"](font, label)
        for row in range(6):
            button[row * 131] = button[(row + 1) * 131 - 1] = 0
        button[:131] = button[-131:] = bytes(131)
        (out / f"focus-{filename}.pgm").write_bytes(b"P5\n131 6\n255\n" + button)
    return (
        "15500 seek-focus down ../focus-restore.pgm\n17600 tap-visible enter\n"
        "19000 capture restored\n20000 seek-focus up ../focus-save.pgm\n"
        "22100 tap-visible enter\n24000 capture restored-save\n"
        "25000 tap on\n29000 capture returned\n"
    )


def check_home_note(state: Path, expected: bytes) -> None:
    entry = runpy.run_path(str(HERE / "verify_entry.py"))
    _, read, _ = entry["no_toolbox"](
        (state / "sram").read_bytes(), (state / "flash").read_bytes(), "hp48gii"
    )
    if home_string(read, b"HPCNOTE") != expected:
        raise ValueError("unexpected HOME note after Notebook exit")


def check_resume(phase: Path, expected: bytes, port0: bool, restore_backup: bool) -> None:
    # Observe HOME and the LCD independently so a failed frame cannot hide
    # the persistence result, and a failed save cannot hide the screen.
    failures = []
    try:
        check_home_note(phase / "state", expected)
        print("Notebook resume: HOME contents match", flush=True)
    except (OSError, ValueError) as exc:
        failures.append(f"HOME: {exc}")
    try:
        check_editor(
            phase,
            "20" if port0 else "314",
            read_only_save=not port0,
            repeat_save=port0,
            restore_backup=restore_backup,
        )
        print("Notebook resume: display matches", flush=True)
    except (AssertionError, OSError, ValueError) as exc:
        failures.append(f"display: {exc}")
    if failures:
        raise ValueError("Notebook resume: " + "; ".join(failures))


def stock_workspace(samples: Path, out: Path, port0: bool) -> None:
    verifier = runpy.run_path(str(HERE / "verify_entry.py"))
    resources = runpy.run_path(str(E2E / "harness/verify-resource-snapshots.py"))
    flash = (out / "clean/state/flash").read_bytes()
    gaps: dict[str, dict[str, int]] = {}
    for launch in ("run", "resume"):
        phases = ["deposited", "editor", "typed"]
        if launch == "resume":
            phases.extend(
                ("first-save", "unchanged-save", "second-save") if port0 else ("read-only-save",)
            )
        phases.append("returned")
        gaps[launch] = {}
        for phase in phases:
            prefix = samples / f"{launch}-{phase}"
            ram = prefix.with_suffix(".sram").read_bytes()
            meta = json.loads(prefix.with_suffix(".json").read_text())
            resources["metadata"](meta, resources["MODELS"]["hp48gii"], phase, len(ram))
            _, word = verifier["mapping"](ram, flash, "hp48gii")
            rstk, dstk = word(0x806F3), word(0x806F8)
            if not 0x80000 <= rstk <= dstk < 0x100000:
                raise ValueError(f"{launch}/{phase}: invalid Stock stack bounds")
            gap = dstk - rstk
            if word(0x80E9B) != gap // 5:
                raise ValueError(f"{launch}/{phase}: AVMEM differs from the Stock stack gap")
            gaps[launch][phase] = gap
    (out / "stock-workspace.json").write_text(
        json.dumps({"stack_gap_nibbles": gaps}, indent=2) + "\n"
    )


def main(samples: Path) -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("nor", "dist", "toolchain", "output"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument(
        "--fixture", choices=("independent-entry", "independent-hpc1"), default="independent-entry"
    )
    parser.add_argument("--notebook", type=Path, help="run an installed-SDK HP48gII Notebook image")
    parser.add_argument(
        "--port0", action="store_true", help="install and recall Notebook in Port 0"
    )
    parser.add_argument(
        "--preserve-stack", action="store_true", help="verify preservation of user stack values"
    )
    args = parser.parse_args()
    if args.preserve_stack and not args.notebook:
        parser.error("--preserve-stack requires --notebook")
    if args.port0 and not args.notebook:
        parser.error("--port0 requires --notebook")
    if args.notebook and args.fixture != "independent-hpc1":
        parser.error("--notebook requires --fixture independent-hpc1")
    fixture = E2E / args.fixture
    if args.fixture == "independent-hpc1":
        builder, verifier, snapshot_check = (
            "build_hpc1.py",
            "verify_hpc1.py",
            "check_hpc1_snapshot.py",
        )
    else:
        builder, verifier, snapshot_check = "build.py", "verify_entry.py", "check-snapshot.py"
    out = args.output.resolve()
    out.mkdir(parents=True)
    profile = json.loads((E2E / "targets/hp48gii.json").read_text())
    spec = SimpleNamespace(
        model="hp48gii", profile=profile, dist=args.dist.resolve(), flash_busy_reads=0
    )
    state = out / "clean/state"
    artifact = out / "artifact"
    subprocess.run(
        [sys.executable, E2E.parents[1] / "tools/prepare-hp48gii-nor.py", args.nor, state],
        check=True,
    )
    subprocess.run(
        [
            sys.executable,
            fixture / builder,
            "--model",
            spec.model,
            "--toolchain",
            args.toolchain.resolve(),
            "--output",
            artifact,
            *(["--preserve-stack"] if args.preserve_stack else []),
            *(["--port0"] if args.port0 else []),
            *(["--notebook", args.notebook.resolve()] if args.notebook else []),
        ],
        check=True,
    )
    with emulator(
        spec, out / "clean", "2000 tap f6\n4000 tap f6\n7000 capture home\n9000 finish-install\n"
    ) as child:
        completed(child, 90)
    type_digits = "3500 capture editor\n4300 tap two\n4900 tap zero\n6000 capture typed\n"
    save = "6600 tap down\n7300 tap enter\n"
    actions = ""
    if args.notebook:
        actions = (
            type_digits
            + (save + "9500 tap on\n" if args.port0 else "8500 tap on\n")
            + "14000 capture returned\n"
        )
    commands = ["-95 CF HOME"]
    if args.preserve_stack:
        commands.append('"first" "second"')
    if args.port0:
        commands.append("'ENTRY48' RCL 'ENTRY48' PURGE :0:NOTES STO 1 :0:TAG STO")
    commands.append(":0:NOTES RCL" if args.port0 else "'ENTRY48' RCL")
    transfer(
        spec,
        out / "run",
        state,
        artifact,
        "ENTRY48",
        package_name="program.HP",
        actions=actions,
        resource_prefix=samples / "run" if args.notebook else None,
        remote_commands=commands if args.port0 or args.preserve_stack else None,
    )
    check_restored_clock(state, out / "run")
    if args.notebook:
        check_editor(out / "run", "")
        seed = b"hpclang-notebook/1\n314"
        if args.port0:
            check_home_note(out / "run/state", b"hpclang-notebook/1\n20")
        else:
            wrap = runpy.run_path(str(E2E.parents[1] / "tools/hp-rpl-string-wrap.py"))[
                "wrap_docstr"
            ]
            (artifact / "NOTE.HP").write_bytes(wrap(seed))
        resume_command = "-95 CF HOME :0:NOTES RCL"
        restore_backup = args.port0 and args.preserve_stack
        if args.port0:
            resume_actions = (
                type_digits
                + save
                + "8250 capture first-save\n8800 tap enter\n9800 capture unchanged-save\n"
                "10200 tap up\n11000 tap two\n11800 tap down\n12600 tap enter\n"
                "14700 capture second-save\n"
            )
            if restore_backup:
                # Keep the first session's note as a Stock-created Port 0 backup.
                resume_command = "-95 CF HOME 'HPCNOTE' RCL :0:HPCNOTE STO :0:NOTES RCL"
                # A resident launcher disables Backup. From Save the enabled
                # controls are Reload, Clock and Port 0 restore.
                resume_actions += restore_actions(out)
            else:
                resume_actions += "15500 tap on\n19500 capture returned\n"
        else:
            # The HOME launcher is read-only, including for an unchanged note.
            resume_actions = (
                "3500 capture editor\n4300 tap down\n5000 tap enter\n6500 capture read-only-save\n"
                "7300 tap up\n8100 tap two\n8800 tap zero\n10100 capture typed\n"
                "11200 tap on\n15000 capture returned\n"
            )
        transfer(
            spec,
            out / "resume",
            out / "run/state",
            artifact,
            "ENTRY48",
            installed=True,
            remote_commands=[resume_command] if args.port0 else None,
            extra_files=[] if args.port0 else [("NOTE.HP", "HPCNOTE")],
            actions=resume_actions,
            resource_prefix=samples / "resume",
            execution_ms=32000 if restore_backup else (23000 if args.port0 else 17000),
        )
        check_restored_clock(out / "run/state", out / "resume")
        snapshot = out / "resume/state"
        expected = seed
        if args.port0:
            expected = b"hpclang-notebook/1\n20" if restore_backup else b"hpclang-notebook/1\n20202"
        check_resume(out / "resume", expected, args.port0, restore_backup)
        subprocess.run(
            [
                sys.executable,
                fixture / verifier,
                "--artifact",
                artifact,
                "--baseline",
                state,
                "--state",
                snapshot,
                "--report",
                out / "resume.json",
            ],
            check=True,
        )
    for script, report in ((verifier, "report.json"), (snapshot_check, "corruptions.json")):
        subprocess.run(
            [
                sys.executable,
                fixture / script,
                "--artifact",
                artifact,
                "--baseline",
                state,
                "--state",
                out / "run/state",
                "--report",
                out / report,
            ],
            check=True,
        )

    if args.notebook:
        stock_workspace(samples, out, args.port0)

    if args.port0:
        for phase in ("report.json", "resume.json"):
            snapshot = json.loads((out / phase).read_text())
            if snapshot["port0_name"] != "NOTES" or snapshot["port0_preceding_records"] < 1:
                raise ValueError(f"{phase}: expected NOTES behind another Port 0 record")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="hpclang-hp48-workspace-") as directory:
        main(Path(directory))
