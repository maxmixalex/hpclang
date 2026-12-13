"""Actual catalog growth and original-ROM continuation with controlled A/R1 repairs.

Input is the RAM contrast output from dispatch_capacity.py; this validates
caller-proven repairs, not automatic discovery or Stock GC interception.
"""

from __future__ import annotations

import argparse
import ctypes as c
import hashlib
import json
import struct
import sys
from pathlib import Path
from typing import Any

from arm_emulator import Uc, UcError
from dispatch_identity import IDENTITY_WINDOWS
from relocation_fixture import build_fixture, fixture_sources
from unicorn import UC_ARCH_ARM, UC_HOOK_CODE, UC_MODE_ARM
from unicorn.arm_const import UC_ARM_REG_R4, UC_ARM_REG_R5, UC_ARM_REG_R7, UC_ARM_REG_SP

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument(
    "--state",
    type=Path,
    required=True,
    help="original Stock predicate snapshot, supplies flash",
)
parser.add_argument(
    "--prepared-sram",
    type=Path,
    required=True,
    help="dispatch_capacity.py --ram-interior final SRAM",
)
parser.add_argument("--model", choices=("hp49gplus", "hp50g"), required=True)
parser.add_argument("--output", type=Path, required=True)
args = parser.parse_args()
if not __debug__:
    raise RuntimeError("Verification requires assertions enabled")
root = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(root / "tests/e2e/port-recovery"))
from recovery_verify import native_words

out = args.output
out.mkdir(parents=True, exist_ok=True)
(out / "results.json").unlink(missing_ok=True)
base = root / "runtime/core"
build_fixture(out)
MappedRead = c.CFUNCTYPE(c.c_int, c.c_void_p, c.c_uint32, c.c_uint32, c.POINTER(c.c_uint8))


class MappedReader(c.Structure):
    _fields_ = [("read", MappedRead), ("context", c.c_void_p)]


class Guard(c.Structure):
    _fields_ = [(name, c.c_uint32) for name in ("mapping", "field", "expected", "width")]


guards = []
for address, raw in IDENTITY_WINDOWS.items():
    for offset in range(0, len(raw), 5):
        part = raw[offset : offset + 5]
        guards.append(
            Guard(
                2,
                address + offset,
                sum(v << (4 * i) for i, v in enumerate(part)),
                len(part),
            )
        )
guard_array = (Guard * len(guards))(*guards)
lib = c.CDLL(str(out / "geometry.so"))
lib.bank_catalog_grow_dispatch_guarded.argtypes = [
    c.POINTER(c.c_uint8),
    c.POINTER(c.c_uint32),
    c.POINTER(c.c_uint32),
    c.c_uint,
    c.POINTER(c.c_uint32),
    c.POINTER(MappedReader),
    c.POINTER(Guard),
    c.c_uint32,
]
rows: list[dict[str, Any]] = []
rejections: list[dict[str, Any]] = []
model = args.model
flash = (args.state / "flash").read_bytes()
saved = args.prepared_sram.read_bytes()


def verify_dispatch(mask: int) -> None:
    ram = bytearray(saved)
    mapping = native_words(ram, flash)
    cpu = 0x08000000 + (mapping.table - 128) * 4
    top = mapping(0x806F8)
    obj = mapping(top)
    header = obj + 10
    assert mapping(obj) == 0x2A2C and mapping(obj + 5) == 21
    assert mapping(header) == 0x37258 and mapping(header + 5) == 0x351CC
    before = bytes(mapping(at, 1) for at in range(0x80000, 0x100000))
    array = (c.c_uint8 * len(before)).from_buffer_copy(before)
    a, r1, writes = (
        c.c_uint32(0xA5B00000 | header + 5),
        c.c_uint32(0xC6D00000 | header + 5),
        c.c_uint32(),
    )
    reads = []
    fault_address = None
    fault_kind = None

    def read_guard_impl(
        _: object, identity: int, address: int, value: c._Pointer[c.c_uint8]
    ) -> int:
        if identity != 2 or address >= 0x80000:
            return 0
        reads.append(address)
        if address == fault_address and fault_kind == "unavailable":
            return 0
        value[0] = (
            16
            if address == fault_address and fault_kind == "invalid"
            else mapping(address, 1) ^ (1 if address == fault_address else 0)
        )
        return 1

    read_guard = MappedRead(read_guard_impl)

    guard_reader = MappedReader(read_guard, None)
    if mask == 3:
        for fault_address, fault_kind in (
            (0x37258, "changed"),
            (0x3727D, "changed"),
            (0x372D7, "changed"),
            (0x351CC, "changed"),
            (0x352CB, "changed"),
            (0x352CB, "unavailable"),
            (0x352CB, "invalid"),
        ):
            reads.clear()
            result = lib.bank_catalog_grow_dispatch_guarded(
                array,
                c.byref(a),
                c.byref(r1),
                mask,
                c.byref(writes),
                c.byref(guard_reader),
                guard_array,
                len(guards),
            )
            assert result < 0 and writes.value == 0
            assert bytes(array) == before
            assert a.value == (0xA5B00000 | header + 5) and r1.value == (0xC6D00000 | header + 5)
            assert fault_address in reads
            rejections.append(
                {
                    "model": model,
                    "address": fault_address,
                    "kind": fault_kind,
                    "status": result,
                    "zero_writes": True,
                }
            )
        fault_address = fault_kind = None
    reads.clear()
    status = lib.bank_catalog_grow_dispatch_guarded(
        array,
        c.byref(a),
        c.byref(r1),
        mask,
        c.byref(writes),
        c.byref(guard_reader),
        guard_array,
        len(guards),
    )
    assert status == 0, (model, mask, status)
    assert reads == [
        address + i for address, raw in IDENTITY_WINDOWS.items() for i in range(len(raw))
    ]
    changed = bytes(array)
    for at in range(0x80000, 0x100000, 2):
        physical = mapping.physical(at)
        ram[physical - 0x08000000] = changed[at - 0x80000] | changed[at + 1 - 0x80000] << 4
    for offset, v in (
        (0x90C, a.value),
        (0x934, r1.value),
        (0x914, mapping(0x806F3) + 16),
        (0x958, top),
        (0xC24, 0),
    ):
        struct.pack_into("<I", ram, cpu - 0x08000000 + offset, v)
    moved = native_words(ram, flash)
    assert moved(top) == obj + 16
    assert a.value == (0xA5B00000 | (header + 5 + (16 if mask & 1 else 0)))
    assert r1.value == (0xC6D00000 | (header + 5 + (16 if mask & 2 else 0)))
    uc = Uc(UC_ARCH_ARM, UC_MODE_ARM)
    uc.mem_map(0, len(flash))
    uc.mem_write(0, flash)
    uc.mem_map(0x08000000, len(ram))
    uc.mem_write(0x08000000, bytes(ram))
    uc.mem_map(0x300000, 0x10000)
    for reg, v in (
        (UC_ARM_REG_R4, cpu),
        (UC_ARM_REG_R5, struct.unpack_from("<I", flash, 0x296F8)[0]),
        (UC_ARM_REG_R7, 0x3727D),
        (UC_ARM_REG_SP, 0x308000),
    ):
        uc.reg_write(reg, v)
    trace = []

    def hook(uc: Uc, address: int, size: int, data: object) -> None:
        pc = uc.reg_read(UC_ARM_REG_R7)
        trace.append(pc)
        if pc == 0x351E8 or (len(trace) == 7 and pc != 0x351CC) or len(trace) >= 100:
            uc.emu_stop()

    uc.hook_add(UC_HOOK_CODE, hook, begin=0x28898, end=0x28898)
    error = None
    try:
        uc.emu_start(0x28828, 0, count=100000)
    except UcError as exc:
        error = str(exc)
    actual = int.from_bytes(uc.mem_read(cpu + 0x90C, 4), "little") & 0xFFFFF
    wanted = int.from_bytes(uc.mem_read(cpu + 0x91C, 4), "little") & 0xFFFFF
    success = bool(trace and trace[-1] == 0x351E8 and actual == wanted == 0x2A2C)
    assert success == bool(mask & 2), (
        model,
        mask,
        trace,
        error,
        hex(actual),
        hex(wanted),
    )
    assert error is None
    assert trace[:6] == [0x3727D, 0x37283, 0x37263, 0x37266, 0x37269, 0x3726C]
    if not mask & 2:
        assert len(trace) == 7 and trace[-1] != 0x351CC, (
            "Wrong dispatch must be observed, not a timeout"
        )
    row = {
        "model": model,
        "mask": mask,
        "status": status,
        "writes": writes.value,
        "trace": [hex(pc) for pc in trace],
        "error": error,
        "actual": actual,
        "wanted": wanted,
        "continuation_pass": success,
    }
    rows.append(row)
    print(
        model,
        mask,
        "continued",
        success,
        "trace",
        len(trace),
        "error",
        error,
        flush=True,
    )


for mask in range(4):
    verify_dispatch(mask)
sources = [
    *fixture_sources(),
    base / "rpl-mutation.h",
    Path(__file__),
    Path(__file__).with_name("dispatch_identity.py"),
    (Path(__file__).resolve().parents[1] / "port-recovery/recovery_verify.py"),
]
report = {
    "cases": rows,
    "commit_guard_rejections": rejections,
    "identity_nibbles": sum(len(raw) for raw in IDENTITY_WINDOWS.values()),
    "scope": "Controlled catalog geometry transaction without catalog publication; original interpreter stopped at comparison or wrong dispatch. Does not establish full reference closure or public registration.",
    "sources": {
        str(p.relative_to(root)): hashlib.sha256(p.read_bytes()).hexdigest() for p in sources
    },
    "inputs": {
        str(p): hashlib.sha256(p.read_bytes()).hexdigest()
        for p in (args.state / "flash", args.prepared_sram)
    },
    "binary_sha256": hashlib.sha256((out / "geometry.so").read_bytes()).hexdigest(),
}
(out / "results.json").write_text(json.dumps(report, indent=2) + "\n")

print(
    "PASS",
    len(rejections),
    "changed/unavailable/invalid ROM guard preflight rejections",
)
