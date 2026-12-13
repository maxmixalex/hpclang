"""Positive and corruption checks for an independent HPC1 snapshot."""

import argparse
import importlib.util
import json
import tempfile
from pathlib import Path

spec = importlib.util.spec_from_file_location("verify", Path(__file__).with_name("verify_hpc1.py"))
if spec is None or spec.loader is None:
    raise ImportError("Could not load the sibling snapshot verifier")
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
parser = argparse.ArgumentParser(description="Verify a real snapshot and reject corrupted copies.")
for name in ("state", "artifact", "baseline", "report"):
    parser.add_argument("--" + name, type=Path, required=True)
args = parser.parse_args()
state, artifact, baseline = args.state, args.artifact, args.baseline
result = m.verify(artifact, state, baseline)
meta = json.loads((artifact / "metadata.json").read_text())
start = result["payload_physical"] - 0x08000000
symbols = meta["symbols"]
cases = {
    "caller-control": ("sram", start + symbols["control"]),
    "restored-control": ("sram", start + symbols["control"] + 8),
    "restored-vector": ("sram", start + symbols["control"] + 16),
    "app-result": ("sram", start + symbols["workspace"] + 8),
    "restored-l1": ("sram", start + symbols["workspace"] + 20),
    "restored-swi": ("sram", start + symbols["workspace"] + 32),
    "arena-alignment": ("sram", start + symbols["workspace"] + 36),
    "boot-model": ("sram", start + symbols["workspace"] + 44),
    "c-control": ("sram", start + symbols["workspace"] + 56),
    "low-guard": ("sram", start + symbols["guard_low"]),
    "high-guard": ("sram", start + symbols["guard_high"]),
    "loaded-code": ("sram", result["arena"][0] - 0x08000000 + 4096),
    "application-data": (
        "sram",
        result["arena"][0] - 0x08000000 + (2 + result["code_pages"]) * 4096,
    ),
    "code": ("sram", start),
    "flash": ("flash", 0x180000),
}
if result["application"] == "notebook":
    del cases["application-data"]
    cases["boot-data"] = ("sram", result["arena"][0] - 0x08000000 + 17 * 4096)
if result["code_pages"] == 16:
    table = result["arena"][0] - 0x08000000
    cases["last-code-page"] = ("sram", table + (256 + 32 + 15) * 4)
    cases["last-rw-page"] = ("sram", table + (result["rw_pages"] - 1) * 4)
if "resident_trailer_nibble" in result:
    cases["resident-code-location"] = (
        "sram",
        (result["resident_trailer_nibble"] + 34) // 2,
    )
if "port0_crc_nibble" in result:
    cases["resident-boot-cookie"] = ("sram", cases["boot-data"][1] + 12)
    cases["port0-crc"] = ("sram", (result["port0_crc_nibble"] + 1) // 2)
if "user_stack_top_first" in result:
    ram = (state / "sram").read_bytes()
    _, read = m.module["mapping"](ram, (state / "flash").read_bytes(), "hp48gii")
    stack = read(0x806F8)
    for level in range(2):
        char = read(stack + 5 * level) + 10
        # HP48gII main RAM starts at physical SRAM +0x8000, with a 256 KiB mirror.
        offset = (0x8000 + (char + 1 - 0x80000) // 2) % len(ram)
        cases[f"user-stack-level-{level + 1}"] = ("sram", offset)
rejected = {}
with tempfile.TemporaryDirectory(prefix="hpclang-entry-negative-") as temp:
    target = Path(temp)
    for name, (file, offset) in cases.items():
        for f in ("sram", "flash"):
            (target / f).write_bytes((state / f).read_bytes())
        data = bytearray((target / file).read_bytes())
        data[offset] ^= 1
        (target / file).write_bytes(data)
        try:
            m.verify(artifact, target, baseline)
        except ValueError as e:
            rejected[name] = str(e)
        else:
            raise RuntimeError("accepted " + name)
args.report.write_text(json.dumps(rejected, indent=2) + "\n")
print(json.dumps(rejected))
