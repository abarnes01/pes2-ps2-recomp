#!/usr/bin/env bash
# Makes dist/PES2-Recomp-<version>-linux-x86_64.AppImage. Runs on Linux and needs mksquashfs, curl and git, nothing else.
# It packs only files git tracks (or an unpacked release), so nothing of the game and nothing built can get in.
# usage: scripts/package-appimage.sh <version>
set -euo pipefail
version="${1:?usage: package-appimage.sh <version>}"
root="$(cd "$(dirname "$0")/.." && pwd)"; cd "$root"
runtime_url=https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64
runtime_sha=2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d
mamba_url=https://github.com/mamba-org/micromamba-releases/releases/download/2.10.0-1/micromamba-linux-64
mamba_sha=73ffc9f5294c552c6abf3c647a014e3076a19e6dccd01286302e923a1cba9d1d
fetch() { curl -fsSL -o "$3" "$1"; echo "$2  $3" | sha256sum -c --quiet; }

stage="$(mktemp -d)"; trap 'rm -rf "$stage"' EXIT
dir="$stage/AppDir"; mkdir -p "$dir/source/engine" dist
if [ -e .git ]; then
  git archive HEAD | tar -x -C "$dir/source"
  git -C engine archive HEAD | tar -x -C "$dir/source/engine"
else  # an unpacked release
  tar -c --exclude=./dist --exclude=./PES2 --exclude=./engine/build --exclude=./engine/generated --exclude=./engine/games --exclude=./engine/third_party/wgpu-native . | tar -x -C "$dir/source"
fi
rm -rf "$dir/source/engine/.github"
if find "$dir" -iname '*.iso' -o -iname 'S[CL][A-Z][A-Z]_[0-9]*' -o -iname '*.ps2' -o -iname '*.state' | grep .; then echo "game files in the package: stopped" >&2; exit 1; fi
cp linux/AppRun linux/clang-wrapper linux/tools.lock linux/pes2-recomp.desktop LICENSE "$dir/"
cp assets/pes2.png "$dir/pes2.png"; cp assets/pes2.png "$dir/.DirIcon"
printf '%s-%s\n' "$version" "$(cd "$dir/source" && find . -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum | cut -c1-8)" > "$dir/version"
fetch "$mamba_url" "$mamba_sha" "$dir/micromamba"
fetch "$runtime_url" "$runtime_sha" "$stage/runtime"
chmod 755 "$dir/AppRun" "$dir/micromamba" "$dir/clang-wrapper"
out="dist/PES2-Recomp-$version-linux-x86_64.AppImage"
mksquashfs "$dir" "$stage/fs" -root-owned -noappend -comp zstd -quiet -no-progress
cat "$stage/runtime" "$stage/fs" > "$out"; chmod 755 "$out"
ls -l "$out"; sha256sum "$out"
