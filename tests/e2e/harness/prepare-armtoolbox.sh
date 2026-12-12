#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 1 ]]; then
    echo "usage: $0 <SETUP.BIN destination>" >&2
    exit 2
fi
root="$(cd "$(dirname "$0")/../../.." && pwd)"
archive="$root/.cache/hpcalc/mlreg.zip"
mkdir -p "$(dirname "$archive")" "$(dirname "$1")"
temp="$(mktemp "$archive.XXXXXXXX")"
trap 'rm -f "$temp"' EXIT
if [[ ! -f "$archive" ]]; then
    curl -fL --retry 3 --retry-all-errors --retry-delay 2 \
        https://www.hpcalc.org/hp49/math/statistic/mlreg.zip -o "$temp"
    mv "$temp" "$archive"
fi
unzip -p "$archive" SETUP.BIN > "$temp"
echo "037505b76bed40825627c89e4ac71918de1ab778932a3d7ea651ec772d59331a  $temp" | sha256sum -c -
cp "$temp" "$1"
