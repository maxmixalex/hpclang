"""Check independent-entry results in an emulator snapshot."""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
from collections.abc import Callable
from pathlib import Path
from typing import Any

ROM_SHA256_BY_MODEL = {
    "hp48gii": "7fce66905036b5b66b9f2bffd17900e7cd6e8f037d30eb944d7ff2fa86b3328b",
    "hp49gplus": "894e146c3252191ad3700b17d24bc0669c6f3f0923e9307c1ed4f3d9857477d8",
    "hp50g": "be21f48a44feb9a899a1e9c31799a55e8d1cbdd7e3774e868d64062e41f5105c",
}


def require(condition: object, message: str) -> None:
    if not condition:
        raise ValueError(message)


def mapping(
    ram: bytes, flash: bytes, model: str = "hp50g"
) -> tuple[Callable[[int], int], Callable[..., int]]:
    small = model == "hp48gii"
    size = 0x40000 if small else 0x80000
    require(len(ram) == size, "unexpected SRAM size for " + model)
    words: tuple[int, ...] = struct.unpack(f"<{size // 4}I", ram)
    matches = []
    for table, value in enumerate(words[:-128]):
        if not 0x08000000 <= value < 0x08000000 + len(ram) or value % 2048:
            continue
        if small and value != 0x08008000:
            continue
        if any(words[table + j] != value + j * 2048 for j in (1, 2, 3, 16, 64, 127)):
            continue

        def nib(addr: int, table: int = table) -> int:
            require(0 <= addr < 0x100000, "Saturn address out of range")
            index = table + (addr >> 12) - 128
            require(0 <= index < len(words), "mapping table out of bounds")
            physical = words[index] + (addr & 4095) // 2
            data, offset = (
                (ram, physical - 0x08000000) if physical >= 0x08000000 else (flash, physical)
            )
            if small and data is ram and size <= offset < 2 * size:
                offset -= size  # HP48gII external SRAM mirror
            require(0 <= offset < len(data), "mapped byte out of bounds")
            return (data[offset] >> (4 * (addr & 1))) & 15

        def word(at: int, count: int = 5, nib: Callable[[int], int] = nib) -> int:
            return sum(nib(at + i) << (4 * i) for i in range(count))

        try:
            home = word(0x80711)
            if home >= 0x80000 and word(home) == 0x2A96:
                matches.append((nib, word, words[table : table + 128]))
        except ValueError:
            continue
    require(bool(matches), "native mapping not found")
    require(all(m[2] == matches[0][2] for m in matches), "ambiguous SRAM mapping")
    return matches[0][:2]


def no_toolbox(
    ram: bytes, flash: bytes, model: str = "hp50g"
) -> tuple[Callable[[int], int], Callable[..., int], int]:
    nib, word = mapping(ram, flash, model)
    count = word(0x8611D, 3)
    require(count < 128, "invalid library catalog count")
    require(
        all(word(0x86120 + 16 * i, 3) != 275 for i in range(count)),
        "library 275 present",
    )
    return nib, word, count


def moving_gc_result(read: Callable[..., int], stack_cell: int) -> dict[str, int]:
    """Check the tagged temporary and its recorded pre-GC Saturn address."""
    before = read(read(0x8078E) + 100)
    after = read(stack_cell)
    require(0x80000 <= after < before <= 0x100000 - 42, "temporary did not move down in RAM")
    require(read(after) == 0x2A4E and read(after + 5) == 37, "invalid relocated temporary")
    tag = [int(c, 16) for c in "12345678" * 4]
    require([read(after + 10 + i, 1) for i in range(32)] == tag, "relocated payload changed")
    return {"before": before, "after": after}


def check_payload(
    actual: bytes,
    meta: dict[str, Any],
    physical: int,
    workspace_check: Callable[[tuple[int, ...]], None] | None = None,
) -> tuple[int, ...]:
    symbols = meta["symbols"]
    expected = bytes.fromhex(meta["blob"])
    result = struct.unpack_from("<134I", actual, symbols["workspace"])
    if workspace_check is not None:
        workspace_check(result)
    else:
        low, high = (physical + symbols["stack_start"], physical + symbols["stack_end"])
        checksum = 0x12345678
        for i in range(128):
            value = ((i % 32) * 0x10203 + 7) ^ (i * 0x01010101)
            require(result[6 + i] == value, "result[6 + i] == value")
            checksum = (checksum << 3 | checksum >> 29) & 0xFFFFFFFF ^ value
        require(result[1] == checksum, "result[1] == checksum")
        require(
            low <= result[2] and result[2] + 128 <= high,
            "low <= result[2] and result[2] + 128 <= high",
        )
        require(
            low <= result[3] <= result[2] and result[3] % 8 == 0,
            "low <= result[3] <= result[2] and result[3] % 8 == 0",
        )
        require(
            result[4] == physical + symbols["workspace"] and result[5] == result[4] + 536,
            "result[4] == physical + symbols['workspace'] and result[5] == result[4] + 536",
        )
    control = struct.unpack_from("<5I", actual, symbols["control"])
    require(control[0] & 0xFF == 0x10, "expected unmasked user-mode caller")
    require(control[1] & 0xFF == 0xD0, "C exercise did not mask IRQ/FIQ")
    require(control[2] & 0xFF == control[0] & 0xFF, "caller control not restored")
    require(control[3] != 0 and control[3] == control[4], "SWI vector not restored")
    require(len(actual) == len(expected) == meta["size"], "truncated payload")
    for index, (before, after) in enumerate(zip(expected, actual, strict=False)):
        if symbols["control"] <= index < symbols["control"] + 20:
            continue
        if symbols["workspace"] <= index < symbols["workspace"] + 536:
            continue
        if symbols["stack_start"] <= index < symbols["stack_end"]:
            continue
        require(before == after, "before == after")
    return control


def verify(
    artifact: Path,
    root: Path,
    baseline: Path,
    *,
    marker_value: int = 0x48504343,
    workspace_check: Callable[[tuple[int, ...]], None] | None = None,
) -> dict[str, Any]:
    manifest = json.loads((artifact / "build.json").read_text())
    model = manifest.get("model", "hp50g")
    require(model in ROM_SHA256_BY_MODEL, "unknown entry model")
    flash = (root / "flash").read_bytes()
    require(
        hashlib.sha256(flash[:0x140000]).hexdigest() == ROM_SHA256_BY_MODEL[model],
        "unqualified ROM for " + model,
    )
    no_toolbox((baseline / "sram").read_bytes(), (baseline / "flash").read_bytes(), model)
    ram = (root / "sram").read_bytes()
    nib, word, _ = no_toolbox(ram, flash, model)
    for name, digest in manifest["outputs"].items():
        require(Path(name).name == name, "invalid manifest filename")
        require(
            hashlib.sha256((artifact / name).read_bytes()).hexdigest() == digest,
            "artifact changed: " + name,
        )

    obj = word(word(0x806F8))
    require(
        word(obj) == 0x2614 and word(obj + 5) == 12 and (nib(obj + 16) == 0),
        "word(obj) == 0x2614 and word(obj + 5) == 12 and (nib(obj + 16) == 0)",
    )
    require(
        sum(nib(obj + 10 + i) * 10**i for i in range(6)) == 124275,
        "sum((nib(obj + 10 + i) * 10 ** i for i in range(6))) == 124275",
    )
    meta = json.loads((artifact / "metadata.json").read_text())
    symbols = meta["symbols"]
    marker = struct.pack("<I", marker_value)
    hits = [i for i in range(len(ram) - 3) if ram.startswith(marker, i)]
    candidates = []
    expected = bytes.fromhex(meta["blob"])
    for hit in hits:
        start = hit - symbols["workspace"]
        if start >= 0 and ram[start : start + 32] == expected[:32]:
            candidates.append(start)
    require(len(candidates) == 1, "len(candidates) == 1")
    start = candidates[0]
    require(start % 4 == 0, "start % 4 == 0")
    physical = 0x08000000 + start
    actual = ram[start : start + meta["size"]]
    control = check_payload(actual, meta, physical, workspace_check)

    def nibbles(data: bytes) -> str:
        return "".join(f"{b & 15:x}{b >> 4:x}" for b in data)

    program = nibbles((artifact / "program.HP").read_bytes()[8:])
    prefix = program[: meta["prefix"]]
    packed = nibbles(ram)
    owners = [
        i
        for i in range(len(packed))
        if packed.startswith(prefix, i)
        and i + len(prefix) <= start * 2
        and (start * 2 + meta["size"] * 2 <= i + len(prefix) + meta["reserve"])
    ]
    require(len(owners) == 1, "len(owners) == 1")
    require(
        flash == (baseline / "flash").read_bytes(),
        "flash == (baseline / 'flash').read_bytes()",
    )
    return {
        "complete": True,
        "scope": f"{model} entry/return snapshot",
        "payload_physical": physical,
        "owned_stack_bytes": symbols["stack_end"] - symbols["stack_start"],
        "cpsr_control": [value & 0xFF for value in control[:3]],
        "swi_vector": list(control[3:]),
        "program_sha256": hashlib.sha256((artifact / "program.HP").read_bytes()).hexdigest(),
        "state_sha256": {
            name: hashlib.sha256((root / name).read_bytes()).hexdigest()
            for name in ("flash", "sram")
        },
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--artifact", type=Path, required=True)
    parser.add_argument("--state", type=Path, required=True)
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    result = verify(args.artifact, args.state, args.baseline)
    args.report.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result))


if __name__ == "__main__":
    main()
