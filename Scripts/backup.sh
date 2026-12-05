#!/usr/bin/env bash
# Zips the whole repository folder, .git included, so a copy survives the loss of this machine.
# Build output and the JUCE checkout are left out; both are rebuilt from scratch.
# Usage: Scripts/backup.sh [output_dir]   (default: a "backups" folder beside the repository)
set -euo pipefail

repo="$(cd "$(dirname "$0")/.." && pwd)"
out="${1:-$(dirname "$repo")/backups}"
name="$(basename "$repo")"
stamp="$(date +%Y%m%d-%H%M%S)"
commit="$(git -C "$repo" rev-parse --short HEAD 2>/dev/null || echo nocommit)"
dirty=""
if [ -n "$(git -C "$repo" status --porcelain)" ]; then dirty="-uncommitted"; fi

mkdir -p "$out"
file="$out/${name}-${stamp}-${commit}${dirty}.zip"
(cd "$(dirname "$repo")" && zip -qr "$file" "$name" -x "$name/build/*" "$name/ThirdParty/*")
unzip -tq "$file" >/dev/null
(cd "$out" && sha256sum "$(basename "$file")" > "$(basename "$file").sha256")
echo "$file"
