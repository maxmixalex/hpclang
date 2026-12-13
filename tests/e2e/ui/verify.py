#!/usr/bin/env python3
"""Verify the device-manager LCD checkpoints independently of guest assertions."""

from __future__ import annotations

import argparse
import hashlib
import itertools
import json
import struct
from collections.abc import Callable
from pathlib import Path
from typing import Any

# Processing ceilings for the maintained device-manager workload, not a
# hardware key-to-pixel latency guarantee. Keep common limits across models.
FRAME_BUDGET_US = 100_000
INPUT_BUDGET_US = 5_000


def read_frame(path: Path, height: int) -> bytes:
    data = path.read_bytes()
    header = f"P5\n132 {height}\n255\n".encode()
    assert data.startswith(header), f"{path}: geometry"
    pixels = data[len(header) :]
    assert len(pixels) == 132 * height, f"{path}: truncated pixels"
    visible = bytes(pixels[y * 132 + x] for y in range(height) for x in range(131))
    assert set(visible) == {0, 255}, f"{path}: expected populated monochrome UI"
    return pixels


def waveform(
    pixels: bytes, top: int, prefix: Path, *, stride: int = 132, revision: int = 2
) -> None:
    for i in range(32):
        phase = (i + 3 * revision) % 32
        sample = min(phase, 31 - phase) * 64
        x = i * 130 // 31
        y = top + 23 - sample * 23 // 1023
        assert pixels[y * stride + x] == 0, f"{prefix}: missing wave vertex {i} at {x},{y}"
    assert pixels[top * stride + 65] == 255, f"{prefix}: canvas background overwritten"


def verify_memory(prefix: Path) -> tuple[int, int, int, int]:
    memory = json.loads(Path(f"{prefix}-memory-1.json").read_text())
    assert set(memory) == {"version", "id", "words"}, f"{prefix}: memory report fields"
    assert type(memory["version"]) is int and type(memory["id"]) is int
    assert memory["version"] == 1 and memory["id"] == 1, f"{prefix}: memory report schema"
    assert isinstance(memory["words"], list) and len(memory["words"]) == 8
    assert all(type(value) is int and 0 <= value <= 0xFFFFFFFF for value in memory["words"])
    version, entry, main_peak, final_peak, stack_limit, heap_peak, heap_limit, rw_bytes = memory[
        "words"
    ]
    assert version == 1 and rw_bytes == 36864, f"{prefix}: application memory budget"
    assert 0 < entry <= main_peak <= final_peak < stack_limit == 8192, (
        f"{prefix}: missing or exhausted stack watermark"
    )
    assert all(value % 4 == 0 for value in (entry, main_peak, final_peak))
    assert 0 < heap_peak <= heap_limit < rw_bytes - stack_limit, f"{prefix}: heap budget"
    return final_peak, stack_limit, heap_peak, heap_limit


def verify_stack_pointer(prefix: Path, artifact: Path | None = None) -> dict[str, Any]:
    """Check the shared User/System SP bank against the application stack arena."""
    output = Path(f"{prefix}-stack-pointer-budget.json")
    output.unlink(missing_ok=True)
    touched, limit, _, _ = verify_memory(prefix)
    trace_path = Path(f"{prefix}-stack-pointer.jsonl")
    trace = trace_path.read_bytes()
    rows = [json.loads(line) for line in trace.splitlines()]
    assert rows, f"{prefix}: missing SP observations"
    fields = {"version", "mode", "writes", "minimum", "maximum", "minimum_pc"}
    modes = {}
    for row in rows:
        assert isinstance(row, dict) and set(row) == fields, f"{prefix}: SP report schema"
        assert all(type(row[key]) is int for key in fields)
        assert row["version"] == 1 and 0 < row["writes"] <= 0xFFFFFFFFFFFFFFFF
        mode = row["mode"]
        assert mode in (16, 17, 18, 19, 23, 27, 31) and mode not in modes
        assert 0 <= row["minimum"] <= row["maximum"] <= 0xFFFFFFFF
        assert row["minimum"] % 4 == row["maximum"] % 4 == 0
        assert 0x01200000 <= row["minimum_pc"] < 0x01300000
        assert row["minimum_pc"] % 2 == 0
        modes[mode] = row
    # Bootstrap preserves the caller mode; Stock may enter in User mode.
    # User/System share r13, while exception modes have separate banked stacks.
    application = [modes[mode] for mode in (16, 31) if mode in modes]
    assert application, f"{prefix}: missing application User/System-mode SP"
    top = 0x01100000 + 36864
    assert max(row["maximum"] for row in application) == top, (
        f"{prefix}: wrong application stack top"
    )
    used = top - min(row["minimum"] for row in application)
    assert touched <= used < limit, f"{prefix}: exhausted or incomplete SP observation"
    report = {
        "version": 1,
        "stack_pointer_bytes": used,
        "stack_touched_bytes": touched,
        "stack_limit_bytes": limit,
        "observations": rows,
        "trace_sha256": hashlib.sha256(trace).hexdigest(),
        "memory_sha256": hashlib.sha256(Path(f"{prefix}-memory-1.json").read_bytes()).hexdigest(),
        "scope": "Executed application SP writes in the shared User/System bank; excludes native firmware instructions, exception bank switches and unexecuted paths.",
    }
    if artifact is not None:
        payload = (artifact / "e2e.hpc").read_bytes()
        assert payload[:4] == b"HPC1" and len(payload) >= 16
        assert int.from_bytes(payload[4:8], "little") == len(payload) - 16
        # Exact ARM supervisor body from runtime/bootstrap/sync.S. Matching the
        # whole bounded helper ties the minimum-PC observation to the tested
        # image, rather than attributing arbitrary SVC activity by address alone.
        helper = struct.pack(
            "<14I",
            0xE5824000,
            0xE92D4007,
            0xE1500003,
            0x2A000002,
            0xEE070F3A,
            0xE2800020,
            0xEAFFFFFA,
            0xE3A00000,
            0xEE070F9A,
            0xEE070F15,
            0xE1A00000,
            0xE1A00000,
            0xE8BD4007,
            0xE1B0F00E,
        )
        borrowed = []
        for mode, row in modes.items():
            if mode in (16, 31):
                continue
            assert mode == 19, f"{prefix}: unattributed exception-mode stack"
            offset = 16 + row["minimum_pc"] - 0x01220000 - 4
            assert offset >= 16 and payload[offset : offset + len(helper)] == helper, (
                f"{prefix}: borrowed stack does not match cache-clean supervisor body"
            )
            assert row["maximum"] - row["minimum"] == 16, (
                f"{prefix}: borrowed stack span differs from helper frame"
            )
            borrowed.append(
                {
                    "mode": mode,
                    "helper": "hpclang_cache_clean supervisor",
                    "frame_bytes": 16,
                    "minimum": row["minimum"],
                    "maximum": row["maximum"],
                    "minimum_pc": row["minimum_pc"],
                    "writes": row["writes"],
                }
            )
        report["borrowed_stacks"] = borrowed
        report["payload_sha256"] = hashlib.sha256(payload).hexdigest()
        report["borrowed_scope"] = (
            "Application-PC exception-stack extrema attributed to the linked helper; "
            "not the native stack reservation, total native peak, or unseen paths. "
            "Do not add borrowed bytes to the application arena."
        )
    output.write_text(json.dumps(report, indent=2) + "\n")
    print(f"PASS: {prefix}: observed SP usage {used}/{limit}, touched {touched}")
    return report


def verify_updates(prefix: Path) -> tuple[int, int, int, int]:
    output = Path(f"{prefix}-update-budget.json")
    output.unlink(missing_ok=True)
    source = Path(f"{prefix}-memory-2.json")
    source_bytes = source.read_bytes()
    report = json.loads(source_bytes)
    assert set(report) == {"version", "id", "words"}, f"{prefix}: update report fields"
    assert type(report["version"]) is int and type(report["id"]) is int
    assert report["version"] == 1 and report["id"] == 2, f"{prefix}: update report schema"
    assert isinstance(report["words"], list) and len(report["words"]) == 5
    assert all(type(value) is int and 0 <= value <= 0xFFFFFFFF for value in report["words"])
    version, frame_us, input_us, frames, inputs = report["words"]
    assert version == 1, f"{prefix}: update payload version"
    assert 0 < frame_us < 0xFFFFFFFF and 0 < input_us < 0xFFFFFFFF, (
        f"{prefix}: absent or saturated update timing"
    )
    # Six timed application/theme updates, one font update and two pressure updates.
    assert frames == 9, f"{prefix}: incomplete frame timing coverage"
    assert inputs == 34, f"{prefix}: incomplete key-edge timing"
    assert frame_us <= FRAME_BUDGET_US, f"{prefix}: frame processing exceeds {FRAME_BUDGET_US} us"
    assert input_us <= INPUT_BUDGET_US, f"{prefix}: input processing exceeds {INPUT_BUDGET_US} us"
    output.write_text(
        json.dumps(
            {
                "version": 1,
                "frame_max_us": frame_us,
                "input_max_us": input_us,
                "frame_limit_us": FRAME_BUDGET_US,
                "input_limit_us": INPUT_BUDGET_US,
                "frames": frames,
                "inputs": inputs,
                "source_sha256": hashlib.sha256(source_bytes).hexdigest(),
                "scope": "Fixed UI workload processing in the emulator; excludes polling/queued input latency and hardware performance guarantees.",
            },
            indent=2,
        )
        + "\n"
    )
    return frame_us, input_us, frames, inputs


def verify(prefix: Path, height: int, stock: bool = False) -> None:
    final_peak, stack_limit, heap_peak, heap_limit = verify_memory(prefix)
    frame_us, input_us, frame_samples, input_samples = verify_updates(prefix)
    frames = [read_frame(Path(f"{prefix}-{phase}.pgm"), height) for phase in range(1, 8)]
    assert len(set(frames)) == 7, f"{prefix}: distinct application/theme states missing"

    # The final action increments the model revision from 1 to 2. Its focused
    # eight-pixel button sits at the viewport bottom; a two-pixel gap separates
    # it from the 24-pixel canvas. Check the model's exact waveform vertices on
    # the physical LCD, without calling the renderer or matching an image hash.
    top = height - 34
    pixels = frames[5]
    waveform(pixels, top, prefix)
    # Replacing the renderer keeps the same model, geometry and focused control.
    # Custom canvas paint owns its palette; the surrounding themed UI reverses.
    for y in range(height):
        for x in range(131):
            original = pixels[y * 132 + x]
            expected = original if top <= y < top + 24 else 255 - original
            assert frames[6][y * 132 + x] == expected, (
                f"{prefix}: theme/canvas boundary mismatch at {x},{y}"
            )
    # Stock default fonts have eight-row line metrics on all six models. A
    # Direct context without a ROM mapping must use the six-row packaged font.
    candidates = [size for size in (6, 8) if Path(f"{prefix}-{100 + size}.pgm").exists()]
    assert len(candidates) == 1, f"{prefix}: missing/ambiguous font checkpoint"
    line_height = candidates[0]
    assert not stock or line_height == 8, f"{prefix}: Stock native font unavailable"
    font_pixels = read_frame(Path(f"{prefix}-{100 + line_height}.pgm"), height)
    waveform(font_pixels, height - (28 + line_height), prefix)
    pressure_pixels = read_frame(Path(f"{prefix}-121.pgm"), height)
    assert pressure_pixels == font_pixels, f"{prefix}: allocator exhaustion changed the live UI"
    rebuilt_pixels = read_frame(Path(f"{prefix}-122.pgm"), height)
    assert rebuilt_pixels == font_pixels, f"{prefix}: renderer reconstruction changed the live UI"
    if line_height == 6:
        assert font_pixels == frames[6], f"{prefix}: packaged fallback changed the view"
    else:
        assert font_pixels != frames[6], f"{prefix}: native font did not alter layout"
    print(f"PASS: {prefix}: UI states, waveform, independent theme and font layout")
    print(
        f"PASS: {prefix}: touched stack {final_peak}/{stack_limit}, heap {heap_peak}/{heap_limit}"
    )
    print(
        f"PASS: {prefix}: observed frame/input maxima {frame_us}/{input_us} us, "
        f"samples {frame_samples}/{input_samples} (emulator observations)"
    )


def verify_pool(prefix: Path, model: int) -> int:
    reports = []
    fields = {
        "version",
        "id",
        "model",
        "rw_bytes",
        "stage_pool_pages",
        "native_workspace_pages",
        "native_os_block",
        "pool_l2_physical",
        "physical_pages",
    }
    for checkpoint in (1, 2):
        report = json.loads(Path(f"{prefix}-pool-{checkpoint}.json").read_text())
        assert set(report) == fields, f"{prefix}: pool report schema"
        assert all(
            type(report[key]) is int and 0 <= report[key] <= 0xFFFFFFFF
            for key in fields - {"physical_pages"}
        )
        assert report["version"] == 1 and report.pop("id") == checkpoint
        assert report["model"] == model and report["rw_bytes"] == 36864
        workspace = 2 if model <= 3 else 0
        assert report["native_workspace_pages"] == workspace
        count: int = report["stage_pool_pages"] + workspace
        assert report["stage_pool_pages"] > 0 and count <= 256
        pages = report["physical_pages"]
        assert isinstance(pages, list) and len(pages) == count
        assert all(
            type(page) is int and 0 < page <= 0xFFFFF000 and page % 4096 == 0 for page in pages
        )
        assert len(set(pages)) == count, f"{prefix}: aliased pool pages"
        assert report["pool_l2_physical"] in pages, f"{prefix}: table outside pool"
        reports.append(report)
    assert reports[0] == reports[1], f"{prefix}: pool changed across cleanup"
    print(f"PASS: {prefix}: observed native pool {count} pages ({count * 4096} bytes)")
    return count


def verify_allocation(prefix: Path, model: int) -> int:
    """Cross-check the block and pool; return their union, not total native RAM."""
    pool_pages = verify_pool(prefix, model)
    reports = []
    fields = {
        "version",
        "id",
        "model",
        "pointer",
        "usable_bytes",
        "flags",
        "next",
        "previous",
        "metadata_bytes",
        "mapped_pages",
        "unmapped_usable_bytes",
    }
    # Stock's low SRAM page contains exception vectors and the qualified
    # runtime mode-stack tops (see verify-native-stack-init.py). It cannot
    # belong to this launch's pool/block. This exclusion does not establish
    # individual stack capacities or ownership of the rest of SRAM.
    begin, end = 0x08001000, 0x08040000 if model == 4 else 0x08080000
    for checkpoint in (1, 2):
        report = json.loads(Path(f"{prefix}-allocation-{checkpoint}.json").read_text())
        pool = json.loads(Path(f"{prefix}-pool-{checkpoint}.json").read_text())
        assert set(report) == fields, f"{prefix}: allocation report schema"
        assert all(type(value) is int and 0 <= value <= 0xFFFFFFFF for value in report.values())
        assert report["version"] == 1 and report.pop("id") == checkpoint
        assert report["model"] == model
        pointer, usable = report["pointer"], report["usable_bytes"]
        assert pointer == pool["native_os_block"], f"{prefix}: allocation/pool pointer mismatch"
        assert all(begin <= page <= end - 4096 for page in pool["physical_pages"])
        if not pointer:
            assert not any(report[key] for key in fields - {"version", "id", "model"})
        else:
            assert pointer % 4 == usable % 4 == 0
            assert begin + 16 <= pointer <= end - 4 and usable <= end - pointer - 4
            assert report["metadata_bytes"] == 20 and report["flags"] & 0xF000 in (0x1000, 0x2000)
            for key in ("next", "previous"):
                link = report[key]
                assert not link or (
                    link % 4 == 0 and begin <= link <= end - 16 and link != pointer - 16
                )
            mapped = 0
            for page in pool["physical_pages"]:
                if page < pointer + usable + 4 and page + 4096 > pointer - 16:
                    assert pointer <= page and page + 4096 <= pointer + usable
                    mapped += 1
            assert report["mapped_pages"] == mapped
            assert report["unmapped_usable_bytes"] == usable - mapped * 4096
        reports.append(report)
    assert reports[0] == reports[1], f"{prefix}: allocation changed across cleanup"
    total: int = (
        pool_pages * 4096 + reports[0]["unmapped_usable_bytes"] + reports[0]["metadata_bytes"]
    )
    print(f"PASS: {prefix}: pool/block union {total} bytes (other native allocations excluded)")
    return total


def free_list_covers(
    read32: Callable[[int], int], head: int, begin: int, end: int, heap: int, low: int, high: int
) -> bool:
    """Require a valid complete free list, including a block covering the released extent."""
    assert begin <= low < high <= end and heap in (0x100, 0x200)
    seen, spans = set(), []
    previous = 0
    while head:
        assert head not in seen and head % 4 == 0 and begin <= head <= end - 20
        seen.add(head)
        size, flags, following, backlink = (read32(head + i) for i in range(0, 16, 4))
        assert size % 4 == 0 and size <= end - head - 20
        assert flags & 0xF000 == 0 and flags & 0x300 == heap
        assert backlink == previous and read32(head + 16 + size) == size
        spans.append((head, head + size + 20))
        previous, head = head, following
    spans.sort()
    assert all(left[1] <= right[0] for left, right in itertools.pairwise(spans))
    return any(start <= low and high <= stop for start, stop in spans)


def verify_native_release(prefix: Path, model: int, state: Path, proof: Path | None = None) -> int:
    verify_allocation(prefix, model)
    status_path = state.parent / f"{state.name.removesuffix('-state')}-stock.json"
    status = json.loads(status_path.read_text())
    assert (
        status["status"] == "pass"
        and status["returned"] is True
        and status["return_settled"] is True
    )
    report = json.loads(Path(f"{prefix}-allocation-2.json").read_text())
    pointer = report["pointer"]
    if not pointer:
        if proof:
            proof.write_text(
                json.dumps({"version": 1, "model": model, "pointer": 0, "released_bytes": 0})
                + "\n",
                encoding="utf-8",
            )
        print(f"PASS: {prefix}: no optional native block to release")
        return 0
    rom, ram = (state / "flash").read_bytes(), (state / "sram").read_bytes()
    begin = 0x08000000
    extent = 0x40000 if model == 4 else 0x80000
    assert len(ram) == extent
    end = begin + extent
    pattern = struct.pack("<3I", 0xE2810003, 0xE3C05003, 0xE2854014)
    assert rom.count(pattern) == 1, "unrecognized allocator layout"
    function = rom.index(pattern) - 0x4C
    assert function >= 0
    fingerprint = hashlib.sha256(rom[function : function + 0x158]).hexdigest()
    expected = (
        "b34c84fce1a31f720682ee404ee5b7dca5572ee9199008a6b33c1e4f298a9a12"
        if model == 2
        else "2b15eda432b4983009cd537704439d7c1159e28ae04b3a6a09bd220497166e54"
    )
    assert fingerprint == expected, "unreviewed allocator code"
    instruction = struct.unpack_from("<I", rom, function + 0x58)[0]
    assert instruction & 0xFFFFF000 == 0xE59F6000
    literal = function + 0x60 + (instruction & 0xFFF)
    assert literal <= len(rom) - 4
    roots = struct.unpack_from("<I", rom, literal)[0]

    def read32(address: int) -> int:
        assert address % 4 == 0 and begin <= address <= end - 4
        return int(struct.unpack_from("<I", ram, address - begin)[0])

    heap = report["flags"] & 0x300
    assert heap == 0x100
    head = read32(roots)
    released: int = report["usable_bytes"] + 20
    assert free_list_covers(
        read32, head, begin, end, heap, pointer - 16, pointer + released - 16
    ), f"{prefix}: native allocation not covered by the post-return free list"
    if proof:
        proof.write_text(
            json.dumps(
                {
                    "version": 1,
                    "model": model,
                    "pointer": pointer,
                    "released_bytes": released,
                    "allocator_code_sha256": fingerprint,
                    "flash_sha256": hashlib.sha256(rom).hexdigest(),
                    "sram_sha256": hashlib.sha256(ram).hexdigest(),
                    "free_list_roots": roots,
                    "free_list_head": head,
                },
                indent=2,
            )
            + "\n",
            encoding="utf-8",
        )
    print(f"PASS: {prefix}: {released} native block bytes returned to validated free list")
    return released


def verify_budget(prefix: Path, model: str, artifact: Path) -> dict[str, Any]:
    """Reconcile the observed pool and RW watermarks with this linked image."""
    output = Path(f"{prefix}-budget.json")
    output.unlink(missing_ok=True)
    models = ("hp39gplus", "hp39gs", "hp40gs", "hp48gii", "hp49gplus", "hp50g")
    count = verify_pool(prefix, models.index(model) + 1)
    stack_peak, stack_limit, heap_peak, heap_limit = verify_memory(prefix)
    payload = (artifact / "e2e.hpc").read_bytes()
    layout_bytes = (artifact / "launchers/memory.json").read_bytes()
    layout = json.loads(layout_bytes)
    assert len(payload) >= 16 and payload[:4] == b"HPC1"
    image, static = int.from_bytes(payload[4:8], "little"), int.from_bytes(payload[12:16], "little")
    assert image > 0 and len(payload) == image + 16
    assert layout["version"] == 1 and layout["page_bytes"] == 4096
    app, stage, selected = layout["application"], layout["launcher"], layout["models"][model]
    assert app["image_bytes"] == image and app["static_bytes"] == static
    assert app["code_pages"] == (image + 4095) // 4096
    assert app["boot_pages"] == 1 and app["stack_bytes"] == stack_limit
    assert app["required_rw_bytes"] == app["rw_ceiling_bytes"] == 36864
    keys = ("stage_and_prefix_pages", "stage_stack_pages", "mmu_workspace_pages")
    assert all(type(stage[key]) is int and stage[key] > 0 for key in keys)
    assert stage["stage_stack_pages"] == stage["mmu_workspace_pages"] == 1
    assert 0 < stage["stage_extent_bytes"] <= stage["stage_and_prefix_pages"] * 4096
    workspace = 2 if models.index(model) < 3 else 0
    assert selected["stock_native_workspace_pages"] == workspace
    required = sum(stage[key] for key in keys) + app["code_pages"] + 9 + workspace
    assert selected["minimum_stock_pool_pages"] == required
    assert selected["stock_pool_pages_for_rw_ceiling"] == required
    assert required <= count <= layout["pool_capacity_pages"] == 256
    arena_overhead = 36864 - 4096 - static - stack_limit - heap_limit
    assert arena_overhead >= 0, f"{prefix}: static/stack/heap exceed RW arena"
    report = {
        "version": 1,
        "model": model,
        "payload_sha256": hashlib.sha256(payload).hexdigest(),
        "layout_sha256": hashlib.sha256(layout_bytes).hexdigest(),
        "pool_reserved_bytes": count * 4096,
        "pool_required_bytes": required * 4096,
        "pool_excess_bytes": (count - required) * 4096,
        "rw_bytes": 36864,
        "static_bytes": static,
        "boot_bytes": 4096,
        "stack_limit": stack_limit,
        "stack_touched": stack_peak,
        "heap_limit": heap_limit,
        "heap_extent_peak": heap_peak,
        "arena_other_bytes": arena_overhead,
        "scope": "Observed pool and application arena; excludes native allocator overhead, stored objects and unsampled system peaks. Heap includes renderer and LCD allocations; do not add them again.",
    }
    output.write_text(json.dumps(report, indent=2) + "\n")
    print(f"PASS: {prefix}: pool required/reserved {required * 4096}/{count * 4096} bytes")
    return report


def verify_stage_stack(prefix: Path, model: str, artifact: Path) -> dict[str, Any]:
    """Check observed launcher SP assignments against the actual Stock pool."""
    output = Path(f"{prefix}-stage-stack-budget.json")
    output.unlink(missing_ok=True)
    budget = verify_budget(prefix, model, artifact)
    pool_bytes = Path(f"{prefix}-pool-1.json").read_bytes()
    pool = json.loads(pool_bytes)
    top = 0x01300000 + pool["stage_pool_pages"] * 4096
    source = Path(f"{prefix}-stack-regions.jsonl").read_bytes()
    rows = [json.loads(line) for line in source.splitlines()]
    fields = {
        "version",
        "mode",
        "region",
        "writes",
        "minimum",
        "maximum",
        "minimum_pc",
        "maximum_pc",
    }
    seen = set()
    for row in rows:
        assert isinstance(row, dict) and set(row) in (fields, fields | {"low_sram"})
        assert all(type(row[key]) is int for key in fields)
        assert row["version"] == 1 and 0 < row["writes"] <= 0xFFFFFFFFFFFFFFFF
        assert row["mode"] in (16, 17, 18, 19, 23, 27, 31)
        key = (row["mode"], row["region"])
        assert key not in seen
        seen.add(key)
        assert 0 <= row["minimum"] <= row["maximum"] <= 0xFFFFFFFF
        assert row["minimum"] >> 20 == row["maximum"] >> 20 == row["region"]
        assert row["minimum"] % 4 == row["maximum"] % 4 == 0
        assert 0 <= row["minimum_pc"] <= 0xFFFFFFFF and row["minimum_pc"] % 2 == 0
        assert 0 <= row["maximum_pc"] <= 0xFFFFFFFF and row["maximum_pc"] % 2 == 0
        # The observer optionally adds a low-SRAM subset to native-region
        # rows. Validate that metadata without treating it as launcher capacity.
        if "low_sram" in row:
            assert row["region"] == 128
            low = row["low_sram"]
            if low is not None:
                low_fields = fields - {"version", "mode", "region"}
                assert isinstance(low, dict) and set(low) == low_fields
                assert all(type(low[key]) is int for key in low_fields)
                assert 0 < low["writes"] <= row["writes"]
                assert 0x08000000 <= low["minimum"] <= low["maximum"] < 0x08001000
                assert row["minimum"] <= low["minimum"] <= low["maximum"] <= row["maximum"]
                assert low["minimum"] % 4 == low["maximum"] % 4 == 0
                assert all(
                    0 <= low[key] <= 0xFFFFFFFF and low[key] % 2 == 0
                    for key in ("minimum_pc", "maximum_pc")
                )
    stage = [row for row in rows if row["region"] == 19 and row["mode"] in (16, 31)]
    # The adjacent application-code and post-pool regions contain no shared-bank
    # stack. Do not silently discard a trace that crossed this reservation.
    assert not any(row["region"] in (18, 20) and row["mode"] in (16, 31) for row in rows)
    assert stage and max(row["maximum"] for row in stage) == top - 8
    minimum = min(row["minimum"] for row in stage)
    assert top - 4096 < minimum < top, f"{prefix}: exhausted launcher stack"
    report = {
        "version": 1,
        "model": model,
        "observed_bytes": top - minimum,
        "reserved_bytes": 4096,
        "stack_top": top,
        "trace_sha256": hashlib.sha256(source).hexdigest(),
        "pool_sha256": hashlib.sha256(pool_bytes).hexdigest(),
        "layout_sha256": budget["layout_sha256"],
        "payload_sha256": budget["payload_sha256"],
        "scope": "Observed shared-bank launcher SP assignments in this workload, including eight saved-entry bytes; excludes native/exception stacks and unexecuted paths.",
    }
    output.write_text(json.dumps(report, indent=2) + "\n")
    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("direct", "stock"))
    parser.add_argument("family", choices=("hp39", "hp48", "hp4950"))
    parser.add_argument(
        "--pool", action="store_true", help="require Stock native-pool observations"
    )
    parser.add_argument(
        "--allocation", action="store_true", help="also require validated native-block observations"
    )
    parser.add_argument(
        "--native-release", action="store_true", help="check post-return native free list"
    )
    parser.add_argument(
        "--artifact", type=Path, help="reconcile pool/RW with the linked UI artifact"
    )
    parser.add_argument("--stack-pointer", action="store_true", help="require application SP trace")
    parser.add_argument(
        "--stage-stack", action="store_true", help="require launcher stack-region trace"
    )
    args = parser.parse_args()
    if args.pool and args.mode != "stock":
        parser.error("--pool requires Stock mode")
    if args.allocation and not args.pool:
        parser.error("--allocation requires --pool")
    if args.native_release and not args.allocation:
        parser.error("--native-release requires --allocation")

    if args.artifact and not args.pool:
        parser.error("--artifact requires --pool")
    if args.stage_stack and not args.artifact:
        parser.error("--stage-stack requires --artifact and --pool")
    for target in Path(f"build/{args.mode}-{args.family}-targets.txt").read_text().splitlines():
        Path(f"build/{target}-frame-budget.json").unlink(missing_ok=True)
        Path(f"build/{target}-frame-stage-stack-budget.json").unlink(missing_ok=True)
        verify(
            Path(f"build/{target}-frame"),
            80 if args.family == "hp4950" else 64,
            args.mode == "stock",
        )
        if args.stack_pointer:
            verify_stack_pointer(Path(f"build/{target}-frame"), args.artifact)
        if args.stage_stack:
            verify_stage_stack(Path(f"build/{target}-frame"), target, args.artifact)
        elif args.artifact:
            verify_budget(Path(f"build/{target}-frame"), target, args.artifact)
        if args.pool:
            models = ("hp39gplus", "hp39gs", "hp40gs", "hp48gii", "hp49gplus", "hp50g")
            if args.native_release:
                verify_native_release(
                    Path(f"build/{target}-frame"),
                    models.index(target) + 1,
                    Path(f"build/{target}-state"),
                    Path(f"build/{target}-native-release.json"),
                )
            else:
                check = verify_allocation if args.allocation else verify_pool
                check(Path(f"build/{target}-frame"), models.index(target) + 1)


if __name__ == "__main__":
    main()
