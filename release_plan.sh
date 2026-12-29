#!/usr/bin/env bash
# Menentukan apakah perlu rilis: minimal 3 commit sejak tag v* terakhir.
# Set FORCE_RELEASE=true untuk memaksa rilis (dipakai workflow_dispatch).
# Menulis release=, tag=, version= ke stdout dan catatan rilis ke release-notes.md
set -euo pipefail
prev="$(git describe --tags --abbrev=0 --match 'v*' 2>/dev/null || true)"
range="${prev:+$prev..}HEAD"
count="$(git rev-list --count "$range")"
if [[ "$prev" =~ ^v([0-9]+)\.([0-9]+) ]]; then
    version="${BASH_REMATCH[1]}.$((BASH_REMATCH[2] + 1)).0"
else
    version="1.0.0"
fi
if (( count >= 3 )) || [[ "${FORCE_RELEASE:-false}" == "true" ]]; then release=true; else release=false; fi
{ echo "## Perubahan"; echo; git log "$range" --no-merges --pretty='- %s (%h)'; echo; } > release-notes.md
printf 'release=%s\ntag=v%s\nversion=%s\n' "$release" "$version" "$version"
echo "Commit sejak ${prev:-awal}: $count" >&2
