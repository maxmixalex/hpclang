#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 2 ]]; then
    echo "usage: $0 <target> <runtime-build-dir>" >&2
    exit 2
fi

ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
TARGET="$1"
export HPCLANG_E2E_FRAME_PREFIX="$ROOT/build/$TARGET-frame"
rm -f "$HPCLANG_E2E_FRAME_PREFIX"-*.pgm "$HPCLANG_E2E_FRAME_PREFIX"-*.lcd \
    "$HPCLANG_E2E_FRAME_PREFIX"-memory-*.json
APP_DIR="$(realpath "$2")"
unset HPCLANG_E2E_MIN_POOL_PAGES || true
if [[ -f "$APP_DIR/launchers/memory.json" ]]; then
    minimum_pool=$(python3 - "$APP_DIR/launchers/memory.json" "$TARGET" <<'PY'
import json
import sys
with open(sys.argv[1]) as stream:
    report = json.load(stream)
if report["application"].get("required_rw_bytes") is not None:
    print(report["models"][sys.argv[2]]["minimum_direct_pool_pages"])
PY
    )
    if [[ -n "$minimum_pool" ]]; then
        export HPCLANG_E2E_MIN_POOL_PAGES="$minimum_pool"
    fi
fi
export TARGET

while IFS= read -r line; do
    env_name="${line%%=*}"
    env_value="${line#*=}"
    printf -v "$env_name" '%s' "$env_value"
    export "${env_name?}"
done < <(python3 "$ROOT/tools/e2e-target-env.py" "$ROOT/tests/e2e/targets/$TARGET.json")

export HPCLANG_X50NG_HARNESS=direct
if [[ "$HPCLANG_E2E_FAMILY" == hp48 ]]; then
    export HPCLANG_X50NG_SRAM_SIZE=0x00040000
else
    export HPCLANG_X50NG_SRAM_SIZE=0x00080000
fi
unset HPCLANG_X50NG_UART0 || true

X50="$ROOT/build/x50ng/dist/x50ng"
STATE="$ROOT/build/$TARGET-state"
rm -rf "$STATE"
mkdir -p "$STATE"

X50_ARGS=(
    --datadir="$STATE"
    --overwrite-config
)

case "$HPCLANG_E2E_FAMILY" in
    hp39)
        X50_ARGS+=(--style="$ROOT/build/x50ng/dist/style-40g.css")
        if [[ -n "${HPCLANG_E2E_NOR_PATH:-}" ]]; then
            python3 "$ROOT/tools/prepare-nor-fixture.py" \
                "$ROOT/$HPCLANG_E2E_NOR_PATH" "$STATE" \
                --compression "$HPCLANG_E2E_NOR_COMPRESSION" \
                --bytes "$HPCLANG_E2E_NOR_BYTES" \
                --state-bytes "${HPCLANG_E2E_NOR_STATE_BYTES:-$HPCLANG_E2E_NOR_BYTES}" \
                --sha256 "$HPCLANG_E2E_NOR_SHA256"
        else
            curl -fL --retry 3 \
                "https://www.hpcalc.org/hp39/pc/$HPCLANG_E2E_ARCHIVE" \
                -o "$ROOT/build/$HPCLANG_E2E_ARCHIVE"
            unzip -p \
                "$ROOT/build/$HPCLANG_E2E_ARCHIVE" \
                "$HPCLANG_E2E_MEMBER" \
                > "$ROOT/build/$TARGET-firmware.bin"
            X50_ARGS+=(
                --flash-full
                --bootloader="$ROOT/build/x50ng/dist/firmware/boot-50g.bin"
                --firmware="$ROOT/build/$TARGET-firmware.bin"
            )
        fi
        ;;
    hp48)
        curl -fL --retry 3 --retry-all-errors \
            https://blog.lyc8503.net/en/post/hp39gs-modify/48gii.bin \
            -o "$ROOT/build/hp48gii-nor.bin"
        printf '%s  %s\n' \
            4899102743d3420dc517ae1b489fe2405229be616dbdb1b9f00cc1d0aeae1937 \
            "$ROOT/build/hp48gii-nor.bin" |
            sha256sum -c -
        python3 "$ROOT/tools/prepare-hp48gii-nor.py" \
            "$ROOT/build/hp48gii-nor.bin" "$STATE"
        X50_ARGS+=(
            --style="$ROOT/build/x50ng/dist/style-40g.css"
        )
        ;;
    hp4950)
        SD="$ROOT/build/$TARGET-sd"
        rm -rf "$SD"
        mkdir -p "$SD/ZZHPDIR"
        printf 'HPCLANG-STORAGE\n' > "$SD/HPCLANG.TST"
        printf 'OLD-CONTENT-MUST-BE-TRUNCATED\n' > "$SD/HPCLANG.OUT"
        if [[ "${HPCLANG_E2E_STORAGE_WITNESS:-0}" == 1 ]]; then
            source "$ROOT/tests/e2e/harness/storage-media.sh"
            export TZ=UTC
            touch -d '2024-01-02 03:04:06 UTC' "$SD/HPCLANG.TST"
            prepare_storage_media "$SD"
        fi
        X50_ARGS+=(
            --style="$ROOT/build/x50ng/dist/style-50g.css"
            --sd-dir="$SD"
            --flash
            --bootloader="$ROOT/build/x50ng/dist/firmware/$HPCLANG_E2E_BOOTLOADER"
            --firmware="$ROOT/build/x50ng/dist/firmware/hp4950v215/2MB_FIX/2MB_215f.bin"
        )
        ;;
    *)
        echo "unsupported Direct family: $HPCLANG_E2E_FAMILY" >&2
        exit 2
        ;;
esac

export HPCLANG_X50NG_STAGE0="$APP_DIR/launchers/$TARGET.bin"
HPCLANG_X50NG_RESULT_ADDR="$(cat "$APP_DIR/e2e.result-address")"
export HPCLANG_X50NG_RESULT_ADDR
export HPCLANG_X50NG_BEFORE_PGM="$ROOT/build/$TARGET-before.pgm"
export HPCLANG_X50NG_FAILURE_PGM="$ROOT/build/$TARGET-failure.pgm"
rm -f "$HPCLANG_X50NG_FAILURE_PGM"
export HPCLANG_X50NG_PASS_PGM="$ROOT/build/$TARGET-pass.pgm"
export HPCLANG_X50NG_RETURN_PGM="$ROOT/build/$TARGET-return.pgm"
export HPCLANG_X50NG_E2E_JSON="$ROOT/build/$TARGET-e2e.json"
export HPCLANG_X50NG_LCD_HEIGHT="$HPCLANG_E2E_LCD_HEIGHT"

timeout 35s "$X50" "${X50_ARGS[@]}"
if [[ -n "${HPCLANG_E2E_MIN_POOL_PAGES:-}" ]]; then
    python3 - "$HPCLANG_X50NG_E2E_JSON" <<'PY'
import json
import sys
with open(sys.argv[1]) as stream:
    result = json.load(stream)
if result.get("stage_preflight_rejections") != 4:
    raise SystemExit("missing minimum-RW preflight rejection")
PY
fi
if [[ "${HPCLANG_E2E_STORAGE_WITNESS:-0}" == 1 && "$HPCLANG_E2E_FAMILY" == hp4950 ]]; then
    verify_storage_media
fi

for pgm in "$ROOT"/build/"$TARGET"-*.pgm; do
    [[ -f "$pgm" ]] || continue
    python3 "$ROOT/tools/pgm-to-png.py" "$pgm" "$pgm.png"
done

python3 "$ROOT/tests/e2e/verify.py" "$ROOT/tests/e2e/specs/runtime.json"
