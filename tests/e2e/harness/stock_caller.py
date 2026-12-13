"""Inspect the suspended Stock caller around an HP49g+ or HP50g application."""

from __future__ import annotations

import argparse
import json
from collections.abc import Callable, Collection
from pathlib import Path

from call_roots import attachment_records, catalog_records, port1_word
from recovery_verify import home_string, native_words, require, require_stock_pc
from run import transfer

__all__ = [
    "attachment_bindings",
    "occupied",
    "require",
    "snapshot",
    "verify_example",
    "verify_stack",
]


def snapshot(state: Path, flash: bytes) -> tuple[Callable[..., int], bytes]:
    require_stock_pc(state)
    require((state / "flash").read_bytes() == flash, "Application changed Flash")
    ram = (state / "sram").read_bytes()
    return native_words(ram, flash), ram[0x20000:0x40000]


def attachment_bindings(
    read: Callable[..., int], exclude: Collection[int] = ()
) -> list[tuple[int, int, int]]:
    # Growing the catalog can move RAM wrappers. Compare their contents.
    def table(field: int) -> int:
        return read(field, 15) if field >= 0x80000 else field

    return [(n, table(a), table(b)) for n, a, b in attachment_records(read) if n not in exclude]


def occupied(bank: bytes) -> str:
    # The launcher can use free ERAM. Compare only native records, up to the terminator.
    at = 0x40000
    while prologue := port1_word(bank, at):
        size = 5 + port1_word(bank, at + 5)
        require(prologue in (0x2B40, 0x2B62) and size >= 24, "Invalid Port 1 record")
        at += size
    require(port1_word(bank, at, 6) == 0, "Invalid Port 1 terminator")
    return "".join(f"{port1_word(bank, i, 1):x}" for i in range(0x40000, at))


def verify_stack(read: Callable[..., int]) -> None:
    top = read(0x806F8)
    require(read(0x806FD) == top + 15 and not read(top + 10), "Unexpected caller stack depth")
    for slot, text in ((top, b"CallerB"), (top + 5, b"CallerA")):
        obj = read(slot)
        require(read(obj) == 0x2A2C and read(obj + 5) == 5 + 2 * len(text), "Expected string")
        value = bytes(read(obj + 10 + i * 2, 2) for i in range(len(text)))
        require(value == text, "Caller stack changed")


def verify_example(
    description: str | None,
    symbol: str,
    scenarios: dict[str, str],
    execution_ms: int,
    check_frames: Callable[[Path], int],
) -> None:
    """Launch an SDK example twice on the same Stock image and check each return."""
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument("--target", dest="model", choices=("hp49gplus", "hp50g"), required=True)
    for option in ("state", "dist", "launcher", "output"):
        parser.add_argument(f"--{option}", type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True)
    targets = Path(__file__).resolve().parents[1] / "targets"
    args.profile = json.loads((targets / f"{args.model}.json").read_text())
    args.flash_busy_reads = 0
    source = args.state
    flash = (source / "flash").read_bytes()
    before, bank = snapshot(source, flash)
    for index, (case, actions) in enumerate(scenarios.items()):
        phase = args.output / case
        # Enter can duplicate the stack top. ON can interrupt the following STO.
        # A different marker on every run rules out a leftover success.
        commands = [
            '-95 CF HOME CLEAR "CallerA" "CallerB"',
            rf"""\{{171}} '{symbol}' RCL PrRUN "{case}" 'HPCDONE' STO \{{187}}""",
        ]
        transfer(
            args,
            phase,
            source,
            args.launcher.parent,
            symbol,
            package_name=args.launcher.name,
            installed=index > 0,
            remote_commands=commands,
            actions=actions,
            execution_ms=execution_ms,
        )
        source = phase / "state"
        frames = check_frames(phase)
        read, after = snapshot(source, flash)
        require(home_string(read, b"HPCDONE") == case.encode(), f"Caller interrupted by {case}")
        verify_stack(read)
        require(occupied(bank) == occupied(after), f"{symbol} changed Port 1")
        require(
            catalog_records(before) == catalog_records(read), f"{symbol} changed library catalog"
        )
        print(f"PASS: {args.model} {symbol} frames, {case} exit and caller resume", flush=True)
    result = {"model": args.model, "frames_per_run": frames, "exits": list(scenarios)}
    (args.output / "result.json").write_text(json.dumps(result, indent=2) + "\n")
