"""Summarize failed Stock Flash snapshots without uploading complete firmware images."""

import hashlib
import json
from pathlib import Path
import sys


def summarize(root):
    baseline = root / "clean" / "state" / "flash"
    original = baseline.read_bytes() if baseline.is_file() else b""
    snapshots = {}
    for path in sorted(root.rglob("flash")):
        if not path.is_file():
            continue
        data = path.read_bytes()
        changed = {}
        for offset in range(0, max(len(data), len(original)), 4096):
            sector = data[offset : offset + 4096]
            if sector != original[offset : offset + 4096]:
                changed[hex(offset)] = hashlib.sha256(sector).hexdigest() if sector else None
        snapshots[path.relative_to(root).as_posix()] = {
            "bytes": len(data),
            "sha256": hashlib.sha256(data).hexdigest(),
            "changed_sector_sha256": changed,
        }
    return {
        "baseline": "clean/state/flash" if baseline.is_file() else None,
        "sector_bytes": 4096,
        "snapshots": snapshots,
    }


if __name__ == "__main__":
    root = Path(sys.argv[1])
    if root.is_dir():
        (root / "flash-diagnostics.json").write_text(
            json.dumps(summarize(root), indent=2) + "\n", encoding="utf-8"
        )
