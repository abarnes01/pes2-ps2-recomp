#!/usr/bin/env bash
# Makes dist/PES2-Recomp-Setup-<version>-windows.zip for a GitHub release: the setup window, our scripts and the engine's source.
# It packs only files git tracks, so nothing of the game and nothing built can get in. usage: scripts/package.sh <version>
set -euo pipefail
version="${1:?usage: package.sh <version>}"
root="$(cd "$(dirname "$0")/.." && pwd)"; cd "$root"
[ -f "PES2 Setup.exe" ] || bash scripts/build-setup.sh
stage="$(mktemp -d)"; trap 'rm -rf "$stage"' EXIT
name="PES2-Recomp-Setup-$version"; mkdir -p "$stage/$name/engine" dist
tree=$(git write-tree)  # what is staged or committed
git -c core.autocrlf=false archive "$tree" | tar -x -C "$stage/$name"
git -C engine -c core.autocrlf=false archive HEAD | tar -x -C "$stage/$name/engine"
rm -rf "$stage/$name/engine/.github"
cp "PES2 Setup.exe" "$stage/$name/"
if find "$stage" -iname '*.iso' -o -iname 'S[CL][A-Z][A-Z]_[0-9]*' -o -iname '*.ps2' -o -iname '*.state' | grep .; then echo "game files in the package: stopped" >&2; exit 1; fi
py=python3; "$py" -c '' 2>/dev/null || py=python
"$py" - "$stage" "$name" "dist/$name-windows.zip" <<'P'
import os, sys, zipfile
stage, name, out = sys.argv[1:]
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for folder, _, files in os.walk(os.path.join(stage, name)):
        for f in sorted(files):
            path = os.path.join(folder, f)
            z.write(path, os.path.relpath(path, stage))
P
ls -l "dist/$name-windows.zip"
