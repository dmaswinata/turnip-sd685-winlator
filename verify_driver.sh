#!/usr/bin/env bash
# Cek paket sebelum dirilis: arsitektur, entry point HAL Android, dan meta.json.
# Pakai: ./verify_driver.sh <folder berisi .so + meta.json>
set -euo pipefail
DIR="${1:?pakai: verify_driver.sh <folder>}"
READELF="${READELF:-readelf}"
fail() { echo "VERIFIKASI GAGAL: $*" >&2; exit 1; }

META="$DIR/meta.json"
[ -f "$META" ] || fail "meta.json tidak ada"

if ! LIB="$(python3 - "$META" <<'PY'
import json
import re
import sys

try:
    with open(sys.argv[1], encoding="utf-8") as handle:
        meta = json.load(handle)
except (OSError, ValueError) as exc:
    raise SystemExit(f"meta.json tidak bisa dibaca: {exc}")

if meta.get("schemaVersion") != 1:
    raise SystemExit("schemaVersion harus 1")
lib = meta.get("libraryName")
if not isinstance(lib, str) or not re.fullmatch(r"lib[^/\\]+\.so", lib):
    raise SystemExit(f"libraryName tidak valid: {lib!r}")
for key in ("name", "description", "author", "vendor", "packageVersion", "driverVersion"):
    if not isinstance(meta.get(key), str) or not meta[key].strip():
        raise SystemExit(f"field '{key}' kosong/tidak ada di meta.json")
if not isinstance(meta.get("minApi"), int) or meta["minApi"] < 29:
    raise SystemExit("minApi harus integer >= 29")
print(lib)
PY
)"; then
    fail "meta.json tidak valid"
fi

SO="$DIR/$LIB"
[ -f "$SO" ] || fail "$LIB tidak ada"
header="$("$READELF" -h "$SO")"
symbols="$("$READELF" --dyn-syms -W "$SO")"
grep -q 'AArch64' <<<"$header" || fail "bukan ARM64"
grep -qw 'HMI' <<<"$symbols" || fail "simbol HAL 'HMI' tidak ada, Adrenotools tidak bisa memuatnya"
echo "Verifikasi OK: $LIB"
