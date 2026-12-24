#!/usr/bin/env bash
# Applies patches/*.patch to the pinned engine, then builds Pro Evolution Soccer 2 from a disc image.
# usage: scripts/build.sh <pes2.iso> [port.sh options]
set -euo pipefail
[ $# -ge 1 ] && [ -f "$1" ] || { echo "usage: $0 <pes2.iso> [port.sh options]" >&2; exit 2; }
root="$(cd "$(dirname "$0")/.." && pwd)"
export GIT_CEILING_DIRECTORIES="$root"  # an unpacked release inside some other git folder must not be taken for a part of it
iso="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; shift
shopt -s nullglob
for p in "$root"/patches/*.patch; do
  if git -C "$root/engine" apply --reverse --check "$p" 2>/dev/null; then echo "already applied: ${p##*/}"
  else git -C "$root/engine" apply "$p"; echo "applied: ${p##*/}"; fi
done
exec bash "$root/engine/scripts/port.sh" pes2 "$iso" --native-only "$@"
