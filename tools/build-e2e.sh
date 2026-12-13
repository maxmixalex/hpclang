#!/usr/bin/env bash
# Retain the original positional arguments for existing scripts.
set -euo pipefail
if (( $# < 1 || $# > 4 )); then
    echo "usage: $0 <suite> [out-dir] [all|hp39|hp48|hp4950] [universal|model]" >&2
    exit 2
fi
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
args=("$1" --family "${3:-all}" --model "${4:-universal}")
if [[ -n "${2:-}" ]]; then
    args+=(--output "$2")
fi
exec python3 "$ROOT/tools/project.py" e2e "${args[@]}"
