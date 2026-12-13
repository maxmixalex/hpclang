"""Verify the bounded independent HPC1 fixture against the selected model's Stock snapshot."""

from __future__ import annotations

import argparse
import hashlib
import json
import runpy
import struct
from pathlib import Path
from typing import Any

module = runpy.run_path(
    str(Path(__file__).resolve().parent.parent / "independent-entry/verify_entry.py")
)
require = module["require"]


def verify(artifact: Path, state: Path, baseline: Path) -> dict[str, Any]:
    manifest = json.loads((artifact / "build.json").read_text())
    model = manifest.get("model", "hp50g")
    require(model in ("hp48gii", "hp49gplus", "hp50g"), "unsupported fixture model")
    model_id = {"hp48gii": 4, "hp49gplus": 5, "hp50g": 6}[model]
    pages = manifest.get("pool_pages", 6)
    notebook = manifest.get("application") == "notebook"
    wide_pool = pages != 6
    if wide_pool:
        require(
            model == "hp48gii" and (25 <= pages <= 29 if notebook else pages == 29),
            "unsupported HP48gII arena layout",
        )
        code_pages, rw_pages = 16, pages - 17
    else:
        code_pages, rw_pages = 1, 4
    rw_bytes = 4096 * rw_pages
    rom_hash = module["ROM_SHA256_BY_MODEL"][model]
    for name, expected in manifest["outputs"].items():
        require(Path(name).name == name, "invalid artifact path")
        require(
            hashlib.sha256((artifact / name).read_bytes()).hexdigest() == expected,
            "artifact changed: " + name,
        )
    flash = (state / "flash").read_bytes()
    ram = (state / "sram").read_bytes()
    require(
        flash == (baseline / "flash").read_bytes(), "flash == (baseline / 'flash').read_bytes()"
    )
    require(
        hashlib.sha256(flash[:1310720]).hexdigest() == rom_hash,
        f"unexpected {model} firmware",
    )
    module["no_toolbox"]((baseline / "sram").read_bytes(), flash, model)
    nib, word, count = module["no_toolbox"](ram, flash, model)
    stack = word(0x806F8)
    if manifest.get("preserve_stack"):
        for level, value in enumerate((b"second", b"first")):
            obj = word(stack + 5 * level)
            require(
                word(obj) == 0x2A2C and word(obj + 5) == 5 + 2 * len(value), "user stack string"
            )
            require(
                bytes(word(obj + 10 + 2 * i, 2) for i in range(len(value))) == value,
                "user stack value or order changed",
            )
    else:
        obj = word(stack)
        require(word(obj) == 9748 and word(obj + 5) == 12 and nib(obj + 16) == 0, "result integer")
        require(sum(nib(obj + 10 + i) * 10**i for i in range(6)) == 124275, "result marker")
    meta = json.loads((artifact / "metadata.json").read_text())
    symbols = meta["symbols"]
    expected = bytes.fromhex(meta["blob"])
    marker = struct.pack("<I", 843272264)
    candidates = []
    for at in range(len(ram) - 3):
        if ram.startswith(marker, at):
            start = at - symbols["workspace"]
            if start >= 0 and ram[start : start + 32] == expected[:32]:
                candidates.append(start)
    require(len(candidates) == 1, candidates)
    start = candidates[0]
    physical = 134217728 + start
    result = struct.unpack_from("<134I", ram, start + symbols["workspace"])
    require(result[0] == 843272264 and result[1] == 0, result[:16])
    require(
        result[2] == (0 if notebook else 42)
        and result[3:5] == result[5:7]
        and (result[7] == result[8]),
        "incorrect application status or Stock mappings/vector after return",
    )
    require(
        result[11:13] == (model_id, rw_bytes) and (notebook or result[13] == 826495048),
        "unexpected application boot metadata",
    )
    require(
        result[14] & 255 == result[15] & 255 == 208, "result[14] & 255 == result[15] & 255 == 208"
    )
    control = struct.unpack_from("<5I", ram, start + symbols["control"])
    require(
        control[0] & 255 == control[2] & 255 == 16, "control[0] & 255 == control[2] & 255 == 16"
    )
    require(
        control[3] != 0 and control[3] == control[4], "control[3] != 0 and control[3] == control[4]"
    )
    arena = result[9]
    end = result[10]
    require(
        arena % 4096 == 0 and end - arena == 4096 * (1 + code_pages + rw_pages),
        "incorrect pool alignment or size",
    )
    require(
        physical + symbols["arena"] <= arena < end <= physical + symbols["arena_end"],
        "physical + symbols['arena'] <= arena < end <= physical + symbols['arena_end']",
    )
    base = arena - 0x08000000
    if wide_pool:
        for index, first, count in ((256 + 32, 1, code_pages), (0, 1 + code_pages, rw_pages)):
            actual_pages = struct.unpack_from(f"<{count}I", ram, base + 4 * index)
            expected_pages = tuple((arena + (first + i) * 4096) | 0xFFE for i in range(count))
            require(actual_pages == expected_pages, "unexpected HPC1 page descriptors")
    hpc = (artifact / "app.hpc").read_bytes()
    magic, size, entry, rw = struct.unpack_from("<4sIII", hpc)
    require(
        magic == b"HPC1"
        and len(hpc) == size + 16
        and 0 < entry < size
        and (notebook or (rw == 12 and entry & 1)),
        "invalid application image header",
    )
    require(
        ram[arena - 134217728 + 4096 : arena - 134217728 + 4096 + size] == hpc[16:],
        "ram[arena - 134217728 + 4096:arena - 134217728 + 4096 + size] == hpc[16:]",
    )
    if notebook:
        boot = struct.unpack_from("<IIII", ram, base + (1 + code_pages) * 4096)
        require(
            boot[:2] == (model_id, rw_bytes)
            and boot[2]
            and (boot[3] & 1 if manifest.get("port0_backup") else boot[3] == 0),
            "Notebook boot context",
        )
    else:
        require(
            struct.unpack_from("<III", ram, arena - 134217728 + (2 + code_pages) * 4096)
            == (model_id, rw_bytes, 826495048),
            "struct.unpack_from('<III', ram, arena - 134217728 + (2 + code_pages) * 4096) == (model_id, rw_bytes, 826495048)",
        )
    mutable = [
        (symbols["control"], symbols["control"] + 20),
        (symbols["workspace"], symbols["workspace"] + 536),
        (symbols["stack_start"], symbols["stack_end"]),
        (symbols["arena"], symbols["arena_end"]),
    ]
    actual = ram[start : start + meta["size"]]
    require(len(actual) == len(expected), "len(actual) == len(expected)")
    for i, (a, b) in enumerate(zip(actual, expected, strict=False)):
        if not any((lo <= i < hi for lo, hi in mutable)):
            require(a == b, hex(i))

    def nibbles(data: bytes) -> str:
        return "".join(f"{b & 15:x}{b >> 4:x}" for b in data)

    packed = nibbles(ram)
    prefix = nibbles((artifact / "program.HP").read_bytes()[8:])[: meta["prefix"]]
    owners = [
        i
        for i in range(len(packed))
        if packed.startswith(prefix, i)
        and i + len(prefix) <= start * 2
        and (
            start * 2 + max(meta["size"], symbols["arena_end"]) * 2
            <= i + len(prefix) + meta["reserve"]
        )
    ]
    require(len(owners) == 1, "len(owners) == 1")
    report = {
        "complete": True,
        "model": model,
        "payload_physical": physical,
        "app_result": result[2],
        "application": "notebook" if notebook else "probe",
        "boot_model": result[11],
        "rw_bytes": result[12],
        "arena": [arena, end],
        "code_pages": code_pages,
        "rw_pages": rw_pages,
        "entry_control": [control[0] & 255, control[2] & 255],
        "entry_swi": list(control[3:]),
        "l1_before": list(result[3:5]),
        "l1_after": list(result[5:7]),
        "swi_before": result[7],
        "swi_after": result[8],
        "cpsr_control_before": result[14] & 255,
        "cpsr_control_after": result[15] & 255,
        "no_library_275": True,
        "unchanged_flash": True,
        "owned_storage": True,
        "scope": "HP48gII Notebook editor and Stock return"
        if notebook
        else "Embedded Thumb probe through common bootstrap from independent Stock entry",
        "program_sha256": hashlib.sha256((artifact / "program.HP").read_bytes()).hexdigest(),
        "sram_sha256": hashlib.sha256(ram).hexdigest(),
    }
    if manifest.get("resident_image"):
        # The persistent trailer and its distance move together with the Stock object.
        trailer = owners[0] + len(prefix) + meta["reserve"] - 40
        require(
            packed[trailer : trailer + 32] == nibbles(hpc[:16]), "resident image header changed"
        )
        distance = sum(int(packed[trailer + 32 + i], 16) << (4 * i) for i in range(8))
        require(trailer - distance == 2 * (base + 4096), "resident image location changed")
        report["resident_trailer_nibble"] = trailer
    if manifest.get("port0_backup"):
        record = word(0x80716)
        require(model == "hp48gii", "Port 0 model")
        program = owners[0] + 0x70000
        preceding = 0
        while True:
            require(0x80000 <= record <= min(program, 0xF0000 - 10), "Port 0 record address")
            kind = word(record)
            require(kind in (0x2B62, 0x2B40), "Port 0 record type")
            record_end = record + 5 + word(record + 5)
            require(record + 29 <= record_end <= 0xF0000, "Port 0 record extent")
            if program < record_end:
                break
            record = record_end
            preceding += 1
        length = word(record + 10, 2)
        require(kind == 0x2B62 and program == record + 14 + 2 * length, "Port 0 program owner")
        require(word(program - 2, 2) == length and word(record_end - 10) == 0x2911, "Port 0 backup")
        report["port0_name"] = bytes(word(record + 12 + 2 * i, 2) for i in range(length)).decode(
            "latin-1"
        )
        report["port0_preceding_records"] = preceding
        # HP48gII Saturn address 0x80000 starts at SRAM byte offset 0x8000.
        pool_start = 0x70000 + 2 * base
        pool_end = pool_start + 2 * (end - arena)
        require(program <= pool_start < pool_end <= record_end - 10, "pool outside Port 0 program")
        report["port0_record_nibbles"] = record_end - record
        report["mapped_pool_bytes"] = end - arena
        crc = 0
        for at in range(record + 5, record_end - 4):
            crc = (crc >> 4) ^ (((crc ^ nib(at)) & 15) * 0x1081)
        require(crc == word(record_end - 4, 4), "Port 0 backup CRC mismatch")
        report["port0_crc"] = crc
        report["port0_crc_nibble"] = record_end - 4 - 0x70000
    if manifest.get("post_exit_gc"):
        report["post_exit_gc"] = module["moving_gc_result"](word, word(0x806F8) + 5)
    if manifest.get("preserve_stack"):
        report["user_stack_top_first"] = ["second", "first"]
    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("artifact", "state", "baseline", "report"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    result = verify(args.artifact, args.state, args.baseline)
    with args.report.open("x", encoding="utf-8") as output:
        json.dump(result, output, indent=2)
        output.write("\n")
    print(json.dumps(result))


if __name__ == "__main__":
    main()
