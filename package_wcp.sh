#!/usr/bin/env bash
# Package a built Turnip driver as a Winlator .wcp archive.
#
# A .wcp file is a zip containing, flat at the root:
#   libvulkan_freedreno.so  (the driver, per meta.json "libraryName")
#   meta.json               (Adrenotools metadata)
# Import it in Winlator 11.x via Contents -> Graphics Drivers (or the
# driver import menu of your Winlator fork). Do NOT extract it first.
#
# Usage: ./package_wcp.sh [stage_dir] [output.wcp]
#   stage_dir   folder with libvulkan_freedreno.so + meta.json
#               (default: ./stage, as produced by build_turnip.sh)
#   output.wcp  output path (default: ./Turnip-SD685-Winlator11.wcp)
#
# Env: READELF (default: readelf) used by verify_driver.sh.
# Set SKIP_VERIFY=1 to skip verification (not recommended for releases).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
STAGE="${1:-$ROOT/stage}"
OUTPUT="${2:-$ROOT/Turnip-SD685-Winlator11.wcp}"

[ -f "$STAGE/meta.json" ] || { echo "meta.json tidak ditemukan di $STAGE (jalankan build_turnip.sh dulu)" >&2; exit 1; }

LIB="$(python3 - "$STAGE/meta.json" <<'PY'
import json, sys
print(json.load(open(sys.argv[1], encoding="utf-8"))["libraryName"])
PY
)"
[ -f "$STAGE/$LIB" ] || { echo "$LIB tidak ditemukan di $STAGE (jalankan build_turnip.sh dulu)" >&2; exit 1; }

if [ "${SKIP_VERIFY:-0}" != "1" ]; then
    READELF="${READELF:-readelf}" "$ROOT/verify_driver.sh" "$STAGE"
fi

command -v zip >/dev/null || { echo "Perintah 'zip' belum terpasang" >&2; exit 1; }
rm -f "$OUTPUT"
zip -q -j "$OUTPUT" "$STAGE/$LIB" "$STAGE/meta.json"
echo "Selesai: $OUTPUT"
unzip -l "$OUTPUT"
