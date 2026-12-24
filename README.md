<p align="center"><img src="assets/pes2.png" width="128" alt=""></p>

# Pro Evolution Soccer 2: unofficial native port for PC

A fan-made static recompilation of the PS2 version of *Pro Evolution Soccer 2* (2002). It turns **your own copy** of the game into a
native Windows or Linux program (Steam Deck included). It is not an emulator with the game inside: the game's code is translated to C++ and compiled
on your PC, once. After that you start it like any other game.

> **No game files are included, and none can be downloaded here.** You need an image of your own European PS2 disc
> (SLES-51114). The setup builds everything from it on your own computer.

## Legal notice

This is an unofficial fan project. It is not affiliated with, endorsed or sponsored by Konami
or Sony. "Pro Evolution Soccer 2", "PlayStation" and related names are trademarks of their respective owners and are used here only to
say what this software is compatible with.

This repository and its releases contain **no game code and no game assets**: no program from the disc, no recompiled or
disassembled game code, no textures, models, sound, films or screenshots, and no BIOS. They contain only the tools, the
runtime and the setup.

What the setup makes on your PC (the `PES2` folder, `engine/generated`, `engine/build`, `engine/games`) comes from your
disc. **Do not share it or upload it.** The `.gitignore` keeps it out of the repository.

## What works

This is an early version.

| | |
|---|---|
| Menus, films, sound | work: language choice, opening film, title, menus, team selection, match settings |
| Exhibition match | the entrance scene and the first minutes of a match run at full speed; a whole match is not tested yet |
| League, Cup, Master League, Training, Edit Mode | not tested yet |
| Two or more players | not tested yet |
| Saving to the memory card | works: the option file is saved and loads again; league and Master League saves are not tested yet |
| Quick save and quick load | saving and going back in the middle of a match works |
| Steam Deck | an exhibition match holds 50 pictures a second at 2x resolution in Desktop Mode; Gaming Mode is not tested yet |
| Other Linux PCs | not tested yet |

Added to the original:

- Higher resolution (3x by default, up to 8x), fullscreen, keyboard, mouse and controller at the same time.

## You need

- Windows 10 or 11, 64-bit, or a Steam Deck, or 64-bit Linux with Vulkan drivers
- An `.iso` image of your own European PS2 disc, **SLES-51114**. Other releases of the game do not work
- About 7 GB of free space (Linux: 11 GB), and internet for the first setup (285 to 375 MB of build tools)

You do not need Visual Studio, a PS2 BIOS or an emulator.

## Setup on Windows (once)

1. Download `PES2-Recomp-Setup-...-windows.zip` from the
   [Releases page](https://github.com/abarnes01/pes2-ps2-recomp/releases). The green "Code" button's zip does
   not work, because it lacks the engine.
2. Unpack the whole zip into a folder of your own, for example `C:\Games\PES2-Recomp`. Avoid `Program Files`.
3. Start **PES2 Setup.exe**. Windows may warn about an unknown publisher, because the program is not signed: choose
   *More info*, then *Run anyway*.
4. Choose your disc image, and the folder where the game should go.
5. Click **Build the game** and wait 7 minutes on a fast PC, longer on others. The setup checks the disc, downloads the build tools, translates and
   compiles the game, and starts it twice in the background as a practice run.
6. Click **Play**.

From then on, start `PES2.exe` in the game folder. You can move that folder anywhere.
It also starts without the setup's folder, but keep that one if you have the space: when a later level brings code the build
did not know, the game compiles it with the setup's tools while you play.
On the same drive, `pes2.iso` in it takes no extra space.

To update, unpack the new version and run its setup with the same game folder. Your saves and settings stay.

## Setup on Steam Deck and Linux (once)

1. In Desktop Mode, download `PES2-Recomp-...-linux-x86_64.AppImage` from the
   [Releases page](https://github.com/abarnes01/pes2-ps2-recomp/releases) and put it somewhere permanent, for example
   `~/Applications`.
2. Right-click it > *Properties* > *Permissions*, and allow it to run as a program.
3. Start it. It looks for your disc image in the usual places (EmuDeck, RetroDECK, Downloads) or asks you for it, then
   builds the game. This takes about 30 minutes on a Steam Deck: keep it plugged in and awake.
4. The game starts. From then on, the same file starts it directly.

It needs no password and changes nothing in the system. The game, your saves and your settings are in
`~/.local/share/pes2-recomp/PES2`. To build again, run the AppImage with `--setup`; saves and settings stay.
To update, download the new AppImage and run it once with `--setup`.

## Add it to Steam

**Steam Deck and Linux**: in Desktop Mode, right-click the AppImage > *Add to Steam*, or add it in Steam as below. In
Game Mode it fills the screen by itself.

**Windows**:


1. In Steam: *Games* > *Add a Non-Steam Game to My Library* > *Browse*, and choose `PES2.exe`.
2. For fullscreen, open its *Properties* and write `--fullscreen` under *Launch options*.

## Controls

Controller, keyboard and mouse work at the same time. The buttons sit where they do on the PS2, so on an Xbox controller or a Steam Deck
the bottom button (A) is Cross and the right one (B) is Circle. On a PlayStation controller, go by the PS2 column.
This is the game's default setting; *Button Config.* in the setup menu before a match changes it.

| Does | PS2 | Xbox controller, Steam Deck | Keyboard and mouse |
|---|---|---|---|
| Move | Left stick, D-pad | Left stick, D-pad | WASD, arrow keys |
| Short pass; in defence: press | Cross | A | Space, Enter |
| Long pass, cross; in defence: slide | Circle | B | E, middle mouse |
| Shoot; in defence: a team mate presses | Square | X | F |
| Through pass; in defence: goalkeeper comes out | Triangle | Y | Right mouse |
| Change player | L1 | LB / L1 | Left Shift |
| Dash | R1 | RB / R1 | Left mouse |
|  | L2 / R2 | LT / RT, L2 / R2 | Q / R |
| Pause | Start | Menu | Esc |
| Help in the menus | Select | View | Tab |

On a controller, hold **Select (View)** and press **Start (Menu)** for the quick menu with picture, sound and key settings.

**Steam Deck in Desktop Mode**: Steam may keep its desktop layout on, which types keys instead of being a controller: B is then Esc and opens the
pause menu, and the sticks do nothing. Hold the ☰ button until the layout changes to Gamepad (hold it again to go back), or play in Gaming Mode.

These keys belong to the program:

| Key | Does |
|---|---|
| F1 | settings: picture, sound, keys |
| F5 / F8 | quick save / quick load |
| F9 | write a problem report |
| F11 | fullscreen |

### Saving

- **The game's own save**: the option file is offered at the first start and under *Game Options*; choose *Format and save* once. The memory
  card is a file of this program, `data/pes2.ps2`, not a real card.
- **Quick save**: F5 at any moment, F8 goes back to the newest one. A new version of this program may not load old quick
  saves, so use the game's own save for progress you want to keep.

### More settings

The `data` folder is in the game folder. In `data\keys.ini` (used as soon as you click back into the game):

- `mouse_stick = off`: the stick the mouse pushes: `right`, `left` or `off`
- `mouse_speed = 1`: higher is faster, for example `1.5`
- `mouse_invert = y`: turns up and down round

In `data\switches.txt` (used at the next start):

- `PS2_SHOW_REPEATS=1`: hand every picture to the screen, also the ones that are the same as before

## Optional mods

Both are off unless you tick them in the setup, one by one. To change them later, open `data/keys.ini` in the game folder with a text editor, change the
line, and start the game again.

| Line in `keys.ini` | Does |
|---|---|
| `button_icons = steamdeck` | the game's help lines show A, B, X, Y and the Steam Deck's symbols for View and Menu instead of the PS2 buttons. L1, R1, L2 and R2 are the same on both. The pictures are our own drawings. `playstation` switches it off |
| `real_names = on` | 834 players whose names the game had to change get their real ones: *Ronaldo* instead of *Radolno*, *van der Sar* instead of *Oranges025*. 26 national teams, clubs and the classic teams |

We matched the players by number, position, height, age and club, by hand. Where we could not tell who is meant, the game's name stays: most of all in
the squads of China, Slovakia, Bulgaria, Iran and Saudi Arabia, and for some club players. A few matches may be wrong. Corrections are welcome:
`data/mods/real-names.txt` holds the list, one line a player. The names of teams are not changed.

The game writes the names into its option file when you save one. `real_names = off` then leaves them as they are, and `real_names = original` puts the
game's own names back; the setup does that by itself when you take the tick away.

## When something goes wrong

- **"This is not the European PS2 disc"**: the setup only knows SLES-51114.
- **The setup stops**: the last lines in its window say why. Start it again; it goes on where it stopped.
- **50 pictures a second** are normal: this is the European version, and it runs at 50 Hz as on the PS2.
- **A short pause the first time you reach a new part**: the game loads parts of its program from the disc while it runs. What the
  setup did not see is translated at that moment, once.
- **The game runs slowly**: press F1 and lower the resolution.
- **Something looks or sounds wrong**: press F9 at that moment. The report goes to `data\reports`. It contains a picture
  and a copy of the game's memory, so **do not post the whole folder in public**; describe the problem instead.

## Build it yourself

In Git Bash:

    git clone --recurse-submodules https://github.com/abarnes01/pes2-ps2-recomp.git
    cd pes2-ps2-recomp
    powershell -ExecutionPolicy Bypass -File engine/scripts/portable.ps1   # Windows build tools, into engine/tools
    bash scripts/make-game.sh "/path/to/pes2.iso" "/path/to/PES2"

| | |
|---|---|
| `engine/` | [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp), a submodule at a fixed version |
| `mods/` | the two optional mods: button pictures and the list of names |
| `patches/` | our changes to it: starting from a game folder, steadier pictures, a fix in the translator, and one for the sound driver this game waits for at its start |
| `setup/` | the source of `PES2 Setup.exe`; `scripts/build-setup.sh` builds it |
| `scripts/make-game.sh` | what the setup runs |
| `linux/` | the AppImage's start script and its exact list of build tools |
| `scripts/package.sh`, `scripts/package-appimage.sh` | make the release files, from tracked files only |

## Credits

- [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) by exoteric33: the translator and the PS2 runtime
- [PCSX2](https://pcsx2.net): the renderer the engine includes
- Konami, who made *Pro Evolution Soccer 2*

## Licence

GPLv3, see `LICENSE`. Parts of the engine carry their own notices, see `engine/NOTICE.txt`.
