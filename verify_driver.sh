#!/usr/bin/env bash
# Cek paket sebelum dirilis: arsitektur, entry point HAL Android, dan meta.json.
# Pakai: ./verify_driver.sh <folder berisi .so + meta.json>
set -euo pipefail
DIR="${1:?pakai: verify_driver.sh <folder>}"
READELF="${READELF:-readelf}"
LIB="$(python3 -c 'import json,sys; m=json.load(open(sys.argv[1])); assert m["schemaVersion"]==1; print(m["libraryName"])' "$DIR/meta.json")"
SO="$DIR/$LIB"
fail() { echo "VERIFIKASI GAGAL: $*" >&2; exit 1; }
[ -f "$SO" ] || fail "$LIB tidak ada"
header="$("$READELF" -h "$SO")"
symbols="$("$READELF" --dyn-syms -W "$SO")"
grep -q 'AArch64' <<<"$header" || fail "bukan ARM64"
grep -qw 'HMI' <<<"$symbols" || fail "simbol HAL 'HMI' tidak ada, Adrenotools tidak bisa memuatnya"
echo "Verifikasi OK: $LIB"
