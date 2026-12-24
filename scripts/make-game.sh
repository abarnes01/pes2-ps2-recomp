#!/usr/bin/env bash
# Makes the playable game folder from your own disc image. PES2 Setup.exe runs this; it also works by hand:
#   scripts/make-game.sh <pes2.iso> [folder, default ./PES2]
# Lines that start with "@step" are read by the setup window.
set -euo pipefail
[ $# -ge 1 ] || { echo "usage: $0 <pes2.iso> [folder]" >&2; exit 2; }
root="$(cd "$(dirname "$0")/.." && pwd)"
[ -f "$1" ] || { echo "$1: no such file" >&2; exit 1; }
iso="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
out="${2:-$root/PES2}"; mkdir -p "$out"; out="$(cd "$out" && pwd)"
engine="$root/engine"; game="$engine/games/pes2"; native="$engine/build/native-pes2"
tools="$engine/tools/portable"; windows=0
case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) windows=1 ;; esac
[ "$windows" = 0 ] || PATH="$tools/llvm-mingw/bin:$tools/cmake/bin:$tools/ninja:$tools/python:$PATH:$tools/mingit/cmd:$tools/mingit/usr/bin:$tools/busybox"
export PATH
if [ -z "${PS2_JOBS:-}" ]; then cores=$(nproc 2>/dev/null || echo 4); export PS2_JOBS=$(( cores > 4 ? cores - 2 : cores )); fi
ext=; [ "$windows" = 0 ] || ext=.exe

echo "@step 1 Getting the build tools"
bash "$engine/scripts/setup.sh" --native-only
echo "@step 2 Checking your disc"
py=python3; "$py" -c '' 2>/dev/null || py=python
"$py" -I "$root/scripts/check_disc.py" "$iso"
# settings/build.txt: how this game is explored and what the practice run presses. settings/entries.txt: addresses of code the
# translator does not find by itself (numbers only, nothing of the game).
explore=0; explore_frames=3600; practice_frames=3000; practice=()
while read -r key value; do case "$key" in explore) explore="$value" ;; explore_frames) explore_frames="$value" ;; practice_frames) practice_frames="$value" ;;
  press) practice+=(--press "$value") ;; axis) practice+=(--axis "$value") ;; esac; done < <(tr -d '\r' < "$root/settings/build.txt")
mkdir -p "$game"
if [ -s "$root/settings/entries.txt" ]; then { tr -d '\r' < "$root/settings/entries.txt"; [ ! -f "$game/entries.txt" ] || cat "$game/entries.txt"; } | sort -u > "$game/entries.new"; mv "$game/entries.new" "$game/entries.txt"; fi
options=(--no-explore)
if [ "$explore" != 0 ]; then options=(--rounds "$explore" --frames "$explore_frames"); for ((i = 1; i < ${#practice[@]}; i += 2)); do [ "${practice[i-1]}" != --press ] || options+=(--press "${practice[i]}"); done; fi
echo "@step 3 Translating and building the game"
bash "$root/scripts/build.sh" "$iso" "${options[@]}"

# A short practice run records the vector programs the game builds while it runs; the second build has them.
echo "@step 4 Practice run"
if [ -z "$(ls -A "$game/vu0" 2>/dev/null)" ]; then
  run="$game/practice"; mkdir -p "$run"
  PS2_VU0_RECORD="$game/vu0" PS2_VU_RECORD="$game/vu1" "$native/ps2run$ext" "$game/disc/SLES_511.14" --disc "$iso" --memcard "$run/card.ps2" \
    --misses "$run/misses.txt" --frames "$practice_frames" "${practice[@]}" > "$run/log.txt" 2>&1 \
    || echo "the practice run stopped early; the game still works, see $run/log.txt"
  bash "$root/scripts/build.sh" "$iso" --no-explore
fi

echo "@step 5 Making the game folder"
data="$out/data"; mkdir -p "$data"
if ! cp -f "$native/ps2run$ext" "$out/PES2$ext"; then echo "Pro Evolution Soccer 2 is running: close it, then run the setup again." >&2; exit 1; fi
if [ "$windows" = 1 ]; then for dll in "$native"/*.dll; do cp -f "$dll" "$out/"; done; fi
cp -f "$game/disc/SLES_511.14" "$data/"
deck=0
case "$(cat /sys/devices/virtual/dmi/id/product_name 2>/dev/null || true)" in Jupiter|Galileo) deck=1 ;; esac
if [ ! -f "$data/keys.ini" ]; then
  cp "$root/settings/keys.ini" "$data/"
  # a Steam Deck: 2x fills its screen, and the most exact blending is too much for its graphics chip at 60 Hz
  [ $deck = 0 ] || sed -i 's/^scale = .*/scale = 2/' "$data/keys.ini"
fi
if [ ! -f "$data/switches.txt" ]; then
  cp "$root/settings/switches.txt" "$data/"
  [ $deck = 0 ] || sed -i 's/^PS2_GS_BLEND=.*/PS2_GS_BLEND=2/' "$data/switches.txt"
fi
touch "$data/entries.txt"
if [ ! "$iso" -ef "$out/pes2.iso" ]; then
  # a hard link takes no extra space and leaves your image as it is; on another drive it is a copy
  rm -f "$out/pes2.iso.part"
  ln "$iso" "$out/pes2.iso.part" 2>/dev/null || cp "$iso" "$out/pes2.iso.part"
  mv -f "$out/pes2.iso.part" "$out/pes2.iso"
fi
echo "@step 6 Done"
echo "The game is in $out: start PES2$ext"
