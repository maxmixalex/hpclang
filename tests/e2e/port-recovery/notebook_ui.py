"""Use the public Notebook editor and the calculator's own backup reader."""

from __future__ import annotations

import argparse
from collections.abc import Callable
from pathlib import Path

from recovery_verify import home_string, require, require_stock_pc
from reservation import reader

SIGNATURE = b"hpclang-notebook/1\n"


def install_editor(
    args: argparse.Namespace,
    root: Path,
    baseline: Path,
    *,
    resident: bool,
    transfer: Callable[..., None],
) -> Path:
    build = args.build / "notebook"
    name = "notebook_port1" if resident else "notebook"
    require(
        (build / f"{name}-recovery.hp").read_bytes()
        == (args.build / "autosave-recovery.hp").read_bytes(),
        "Notebook and test application do not share a recovery library",
    )
    root.mkdir()
    if not resident:
        return baseline
    phase = root / "load"
    transfer(
        args,
        phase,
        baseline,
        build / "notebook-independent",
        "LEASRC",
        package_name="DATA.HP",
        extra_files=[("USER.HP", "NBUSER"), ("COPY.HP", "CKCOPY")],
        execute=False,
        remote_commands=["-95 CF HOME LEASRC :1:NBLSE STO", "'LEASRC' PURGE"],
    )
    state = phase / "state"
    require_stock_pc(state)
    require(
        (state / "flash").read_bytes() == (baseline / "flash").read_bytes(),
        "Loading the Port 1 editor changed Flash",
    )
    return state


def save_in_editor(
    args: argparse.Namespace,
    phase: Path,
    source: Path,
    *,
    resident: bool,
    replace: bool,
    transfer: Callable[..., None],
) -> Path:
    # The resident launcher can restore Port 1 and cannot overwrite itself.
    # Its disabled backup button is skipped by keyboard navigation.
    steps = 8 if resident else 9
    start = 3800 if resident else 10500
    ready = start + 1600 + 700 * steps
    actions = "" if resident else "1500 chord rshift two\n3500 tap f1\n6000 tap f1\n"
    actions += f"{start} tap {'zero' if replace else 'two'}\n"
    actions += "".join(f"{start + 1600 + 700 * i} tap down\n" for i in range(steps))
    actions += (
        f"{ready} capture backup\n{ready + 700} tap enter\n"
        f"{ready + 9000} capture saved\n{ready + 10100} tap on\n"
    )
    commands = ["-95 CF HOME CLEAR :2:HPCNOTE RCL 'BEFORE' STO"] if replace else []
    commands.append("-95 CF HOME CLEAR 'NBUSER' RCL" + (" CKCOPY" if resident else ""))
    transfer(
        args,
        phase,
        source,
        args.build / "notebook",
        "NBUSER",
        installed=resident or replace,
        execute=resident,
        package_name=f"notebook-launchers/{args.model}.hp",
        remote_commands=commands,
        actions=actions,
        execution_ms=ready + 15800,
    )
    state = phase / "state"
    require_stock_pc(state)
    if replace:
        require(
            home_string(reader(state), b"BEFORE") == SIGNATURE + b"2",
            "Stock could not read the first Notebook backup",
        )
    return state


def read_after_restart(
    args: argparse.Namespace, phase: Path, source: Path, *, transfer: Callable[..., None]
) -> None:
    transfer(
        args,
        phase,
        source,
        args.build,
        "NBUSER",
        installed=True,
        execute=False,
        remote_commands=["-95 CF HOME CLEAR :2:HPCNOTE RCL 'NBREAD' STO"],
        execution_ms=5400,
    )
    state = phase / "state"
    require_stock_pc(state)
    require(
        home_string(reader(state), b"NBREAD") == SIGNATURE + b"0"
        and home_string(reader(state), b"BEFORE") == SIGNATURE + b"2"
        and (state / "flash").read_bytes() == (source / "flash").read_bytes(),
        "Wrong Notebook backup or changed unrelated data after restart",
    )
