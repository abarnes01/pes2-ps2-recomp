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
explore=0; explore_frames=3600; practice_frames=3000; practice_runs=1; practice=()
while read -r key value; do case "$key" in explore) explore="$value" ;; explore_frames) explore_frames="$value" ;; practice_frames) practice_frames="$value" ;; practice_runs) practice_runs="$value" ;;
  press) practice+=(--press "$value") ;; axis) practice+=(--axis "$value") ;; esac; done < <(tr -d '\r' < "$root/settings/build.txt")
mkdir -p "$game"
# The engine's build drops addresses of loaded code it has not seen yet, so on a fresh install the list goes in again before every build.
add_entries() {
  if [ -s "$root/settings/entries.txt" ]; then { tr -d '\r' < "$root/settings/entries.txt"; [ ! -f "$game/entries.txt" ] || cat "$game/entries.txt"; } | sort -u > "$game/entries.new"; mv "$game/entries.new" "$game/entries.txt"; fi
}
add_entries
options=(--no-explore)
if [ "$explore" != 0 ]; then options=(--rounds "$explore" --frames "$explore_frames"); for ((i = 1; i < ${#practice[@]}; i += 2)); do [ "${practice[i-1]}" != --press ] || options+=(--press "${practice[i]}"); done; fi
echo "@step 3 Translating and building the game"
bash "$root/scripts/build.sh" "$iso" "${options[@]}"

# Practice runs. They record the vector programs the game builds while it runs, and with PS2_EE_LIVE they also translate the code the game
# loads from the disc on the way and note it in overlays/ and entries.txt; the build after each run has all of it. The first run waits for
# those translations, so its menus come later than the presses expect; the second has them built in and gets into a match.
echo "@step 4 Practice run"
run="$game/practice"
if [ ! -f "$run/done" ]; then
  mkdir -p "$run" "$game/overlays"
  for ((i = 1; i <= practice_runs; i++)); do
    echo "practice run $i of $practice_runs"
    rm -f "$run/card.ps2"
    PS2_EE_LIVE=1 PS2_VU0_RECORD="$game/vu0" PS2_VU_RECORD="$game/vu1" "$native/ps2run$ext" "$game/disc/SLES_511.14" --disc "$iso" --game-dir "$game" --memcard "$run/card.ps2" \
      --misses "$run/misses.txt" --frames "$practice_frames" "${practice[@]}" > "$run/log$i.txt" 2>&1 \
      || echo "practice run $i stopped early; the game still works, see $run/log$i.txt"
    add_entries
    bash "$root/scripts/build.sh" "$iso" --no-explore
  done
  touch "$run/done"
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
# Code the build does not have is compiled while the game runs. On a Steam Deck in Gaming Mode that slowed matches down: only compile what is
# really missing, with two processor threads. An install from before gets the lines too; a value the player wrote stays.
for line in PS2_EE_LIVE_BG=0 PS2_EE_LIVE_BGJOBS=2; do grep -q "^${line%%=*}=" "$data/switches.txt" || printf '%s\n' "$line" >> "$data/switches.txt"; done
# the optional mods (keys.ini switches them on); a names file the player changed stays
mkdir -p "$data/mods/steam-deck-buttons"; cp -f "$root"/mods/steam-deck-buttons/*.png "$data/mods/steam-deck-buttons/"
names="$data/mods/real-names.txt"
# the first list had only the Dutch squad and no "@" lines: the new one takes its place, the old one is kept beside it
if [ -f "$names" ] && ! grep -q '^@' "$names"; then mv -f "$names" "$data/mods/real-names.old.txt"; fi
[ -f "$names" ] || cp "$root/mods/real-names.txt" "$names"
if ! grep -q '^#* *button_icons' "$data/keys.ini"; then tail -n 7 "$root/settings/keys.ini" >> "$data/keys.ini"; fi
# What was ticked in the setup window: PES2_MODS holds "buttons", "names", both or nothing. Not set at all: keys.ini stays as it is.
if [ -n "${PES2_MODS+x}" ]; then
  case " $PES2_MODS " in *" buttons "*) icons=steamdeck ;; *) icons=playstation ;; esac
  # names that were on may be in the player's option file: "original" puts the game's own back
  case " $PES2_MODS " in *" names "*) real=on ;; *) if grep -qE '^real_names *= *(on|original)' "$data/keys.ini"; then real=original; else real=off; fi ;; esac
  sed -i "s/^button_icons *=.*/button_icons = $icons/; s/^real_names *=.*/real_names = $real/" "$data/keys.ini"
  echo "mods: button_icons = $icons, real_names = $real"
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
