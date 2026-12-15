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

**Requirements:** Windows 10 or 11 (64 bits), a graphics card with OpenGL 4.5,
and about 3 GB free while building. Windows may warn about an unknown
publisher: the program is not signed.

## Controls

An Xbox-style gamepad, or the keyboard and mouse, acts as the Wii Remote and
Nunchuk.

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

**Esc** pauses and **F11** is full screen. To change the controls, edit
`game\keys.txt`, written at the first start (`build/keys.txt` when built from
source).

## Status

An early version. It boots and plays, with sound, from the title screen
through the prologue, the castle and the flight to the first galaxy (Sky
Station). Not verified yet:

- anything past the start of Sky Station, including taking the first Power
  Star and saving progress;
- a real gamepad (only a virtual one was used);
- AMD and Intel graphics cards;
- disc images other than `.rvz`.

Found a problem? Open an [issue](https://github.com/mpolizel/SMG2WiiRecomp/issues)
and attach `game\log.txt`, or `setup-error.txt` if the build stopped.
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
