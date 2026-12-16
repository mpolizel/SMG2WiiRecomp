# Super Mario Galaxy 2 Recomp

A native recompilation of **Super Mario Galaxy 2** (Wii, USA), built on
[wiikit](https://github.com/vs-sr-dev/wiikit). The game's PowerPC code is
translated to C++ and runs natively, with no emulator underneath.

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

Super Mario Galaxy 2 is a 2010 platform game developed and published by Nintendo for the Wii. It was first announced at E3 2009 and is the sequel to 2007's Super Mario Galaxy.

_Description from [Wikipedia](https://en.wikipedia.org/wiki/Super_Mario_Galaxy_2), CC BY-SA 4.0._

> **You must legally own a copy of the game.** No game data is distributed with
> this project, in the repository or in any release. The recompiled C++ is
> generated locally from your own disc and is never committed. The built game
> contains the game's translated code: please don't share it.

## ☕ Keep the ports coming

<p align="center">
  <a href="https://buymeacoffee.com/mpolizel"><img src="https://img.shields.io/badge/Buy%20me%20a%20coffee-support%20more%20ports-FFDD00?style=for-the-badge&logo=buymeacoffee&logoColor=black" alt="Buy me a coffee"></a>
</p>

**This project is free and always will be.** Every port in this series,
Super Mario Galaxy 2 included, is built with many hours of AI-assisted reverse engineering,
and that AI time is paid. If you enjoy playing it, a coffee at
**[buymeacoffee.com/mpolizel](https://buymeacoffee.com/mpolizel)** keeps the AI running so **more
games can be ported to native Recomp**. Any amount helps, and thank you!

## Download (Windows)

Get the latest `SMG2WiiRecomp-v<version>-Windows-x64.zip` from the
[Releases page](https://github.com/mpolizel/SMG2WiiRecomp/releases).

The zip is a **setup pack**: it contains the recompiler and the build tools,
but no game data. Nothing else needs to be installed. On first run:

1. Unzip anywhere and start `SMG2WiiRecomp.exe`.
2. Choose your own disc image of Super Mario Galaxy 2 (USA): `.iso`, `.wbfs`,
   `.rvz` or `.wia`.
3. The game is built on your PC, once: about a minute on a fast PC, several on
   others. Then it opens.

Start the same program to play again. Your saves are in `game\nand`.

The zip also carries a `recomplauncher.json`, so
[RecompLauncher](https://recomplauncher.com) can set the game up from your disc
image, show its settings and look after the saves.

**Requirements:** Windows 10 or 11 (64 bits), a graphics card with OpenGL 4.5,
and about 3 GB free while building. Windows may warn about an unknown
publisher: the program is not signed.

### Updates

When there is a newer version, the game says so for a few seconds at the start.
Open the menu (**Esc**, or HOME on a Wii Remote) and choose **New version!** to
read what changed and update from there: it is downloaded, the game is built
again without asking for the disc, and it opens. Save first, as progress since
the last save is lost.

- Saves, settings and keys stay. A copy of them is put in `save-backups` before
  each update.
- If the new version cannot be built on your PC, you can go back to the one you
  had.
- **Skip this version** stops the notice for that version, and **Tell me at the
  start: Off** stops looking at the start.

Looking for a version asks GitHub for this project's list of releases; nothing
about you or your game is sent. Started by RecompLauncher, the game does not
look: RecompLauncher keeps it up to date.

From 0.0.3rc or older, which cannot update themselves, extract the new version
over the folder once; saves and settings stay there too.

## Settings menu

Press **Esc** in the game to open the menu. The game pauses behind it.

| | Open it | Use it |
|---|---|---|
| Keyboard and mouse | Esc | Mouse, or arrows and Enter; Esc goes back |
| Gamepad | Hold Start and Back for 1 second | D-pad or left stick; A (bottom button) confirms, B (right button) goes back |
| Wii Remote | HOME | Point, or use the D-pad, and press A; B goes back, HOME closes it |

| Channel | What is in it |
|---|---|
| Picture | Full screen, 16:9 or the whole ultrawide screen, internal resolution, texture filter, 60 Hz full screen, frames per second |
| HDR | On or off, picture brightness, brightest point, highlights |
| Controls | Connecting a Wii Remote, every key and button, pointer and motion speed, stick dead zone, the defaults again |
| Sound | Volume |
| Language | The game's (English, French, Spanish) and the menu's (English, Portuguese) |
| Updates | The button at the bottom right: newer versions |

Everything is kept in `game\settings.ini` and `game\keys.txt`. The picture's
shape, the internal resolution and the game's language change when the game
restarts: the menu has a button for it. Save first, as progress since the last
save is lost.

## Controls

Play it any of these ways:

- **A real Wii Remote and Nunchuk**, over Bluetooth, with no sensor bar (the
  pointer needs a MotionPlus).
- **A gamepad with motion sensors** (Switch Pro Controller, DualShock 4,
  DualSense): turn it to point, shake it to spin.
- **Any other Xbox-style gamepad**, with the pointer on the right stick.
- **Keyboard and mouse**, with the mouse as the pointer.

| | Gamepad (Xbox names) | Keyboard and mouse |
|---|---|---|
| Move (Nunchuk stick) | Left stick | WASD; Left Ctrl to walk |
| Jump, confirm (A) | A | Space, Enter, left click |
| Spin (shake) | X, RB | E, middle click |
| Crouch (Z) | LT | Left Shift |
| Shoot Star Bits, back (B) | RT, B | Right click, Backspace |
| Pointer | Right stick; press it to centre | Mouse |
| Camera (D-pad) | D-pad | Arrows |
| Camera behind Mario (C) | LB | C |
| Plus / Minus | Start / Back | Tab / Q |

### A real Wii Remote

The PC needs Bluetooth. No sensor bar is needed: the pointer comes from a
**MotionPlus** (the add-on, or a Remote with it inside). Without one, use the
mouse as the pointer.

1. In the game press **Esc**, open **Controls**, **Wii Remote**, and choose
   **Connect**.
2. Press the red **SYNC** button inside the Remote's battery cover. Once is
   enough: later, any button connects it. Do not use Windows' own pairing,
   which asks for a PIN.
3. Leave the Remote still on a table for about 3 seconds.
4. Back in the game, point at the middle of the screen and press **1** to centre
   the pointer. Press it again whenever the pointer is off.

If it was used on a console since and no longer connects, the same page offers to
pair it again. `Pair Wii Remote.exe`, beside the game, does the same with the game
closed.

### Gamepads with motion sensors

A gamepad with a gyroscope (Switch Pro Controller, DualShock 4, DualSense) also
moves the pointer as you turn it, and shaking it spins; press the right stick to
centre. The menu turns that off, and sets how fast the pointer follows your hand.

On a Nintendo gamepad A and B are the ones printed on it, as the game's screen
shows them; the other buttons go by place.

### Changing the controls

**Esc** opens the menu, where the controls can be changed, and **F11** is full
screen. The same bindings are in `game\keys.txt`, a text file (`build/keys.txt`
when built from source).

## Picture

The game is drawn at your screen's resolution, whatever the window's size, and
keeps its 16:9 shape. Full screen (**F11**) sets
the screen to 60 Hz, or a multiple of it, while you play: at 100 or 144 Hz the
game's 60 frames a second would stutter slightly. With a strong graphics card,
a higher internal resolution in the menu also smooths the edges.

**Ultrawide.** *Picture shape: Fill the screen* widens the camera, so a 21:9 or
32:9 monitor shows more of the world at the sides. The score and the menus keep
their shape, in the middle.

**HDR.** The game was made without HDR. This mode raises the small bright lights
(stars, lava, sparkles) above plain white and leaves the rest as it was. Turn
HDR on in Windows first (Win + Alt + B, with the game on that screen). It needs
a graphics driver that shares pictures between OpenGL and Direct3D
(`WGL_NV_DX_interop2`); without it the picture stays as before. If the screen
flickers on the Windows desktop too, the cable or the port cannot carry the
signal: try a lower refresh rate or an Ultra High Speed HDMI cable.

The menu's choices can also be given for a start, after the program's name:
`--fullscreen`, `--hdr`, `--aspect screen`, `--scale 6`, `--language fr`.

## Status

An early version. It boots and plays, with sound, from the title screen
through the prologue, the castle and the flight to the first galaxy (Sky
Station). Not verified yet:

- anything past the start of Sky Station, including taking the first Power
  Star and saving progress;
- gamepads other than the Switch Pro Controller, which works, as does a real Wii
  Remote with a Nunchuk and a MotionPlus;
- AMD and Intel graphics cards;
- ultrawide past the start of Sky Station;
- disc images other than `.rvz`.

Found a problem? Open an [issue](https://github.com/mpolizel/SMG2WiiRecomp/issues)
and attach `game\game.log`, or `setup-error.txt` if the build stopped.
[docs/STATUS.md](docs/STATUS.md) has the details and the changes made to wiikit.

## Disc identity

| | |
|---|---|
| Game | Super Mario Galaxy 2 |
| Publisher | Nintendo |
| Year | 2010 |
| Region | USA (North America) |
| Game ID | `SB4E01` |
| `main.dol` SHA-1 | `7d79810889824edd01c4ff02624713060a69818c` |

The setup refuses anything else, so a different or modified disc fails
immediately instead of producing subtly wrong output.

## Build from source

With [MSYS2](https://www.msys2.org/) (clang64: clang, cmake, ninja, SDL3) and
Python 3.14 or newer, in Git Bash. Clone the repository: GitHub's source zip
lacks the wiikit submodule.

```sh
git clone https://github.com/mpolizel/SMG2WiiRecomp.git
cd SMG2WiiRecomp
git -c core.autocrlf=false submodule update --init
git -C wiikit apply ../patches/wiikit-smg2.patch
export PYTHONUTF8=1 PATH=/c/msys64/clang64/bin:$PATH
```

1. Extract your disc (much faster with `pycryptodome` installed):
   `python -m wiikit.disc "/path/to/your disc.rvz" --extract build/extract`
2. Save `config/SB4E01/symbols.txt` from
   [Garigari](https://github.com/SMGCommunity/Garigari) as
   `build/ref/garigari_symbols.txt`.
3. Translate and compile:

```sh
python tools/names.py build/ref/garigari_symbols.txt
python -m wiikit.recomp build/extract/sys/main.dol --out build/recomp \
  --symbols build/names.tsv --hooks tools/smg2-hooks.txt \
  --sel build/extract/files/ModuleData/product.sel \
  --rso build/extract/files/ModuleData/HomeButtonMenuWrapperRSO.rso
cmake -S build/recomp -B build/recomp-build -G Ninja -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE=-O1 -DWIIKIT_EXTRA=$(pwd -W)/tools/smg2.cmake
ninja -C build/recomp-build
```

`play.cmd` opens the game.

## Layout

| Path | What lives there |
|---|---|
| `wiikit/` | Framework submodule: the recompiler and the Wii runtime |
| `patches/` | This project's changes to wiikit |
| `tools/` | The game's own layer (`smg2.cpp`), symbol names, test tools |
| `packaging/windows/` | The launcher, the setup and `package.sh`, which makes the release zip |
| `docs/STATUS.md` | What works, what doesn't, and how it was checked |
| `build/` | Your disc's files and the generated C++. Never committed |

## License

This project's own source is under the MIT license in `LICENSE`; wiikit is MIT
too (`wiikit/LICENSE`). Symbol names come from Garigari, and JAudio2 knowledge
from Petari, the SMGCommunity decompilations (CC0). None of these cover the
game data, which is not distributed here. Not affiliated with Nintendo.

---

<p align="center">
  Enjoying Super Mario Galaxy 2 Recomp? <a href="https://buymeacoffee.com/mpolizel"><b>☕ Buy me a coffee</b></a> to help
  bring the next game to native Recomp.
</p>
