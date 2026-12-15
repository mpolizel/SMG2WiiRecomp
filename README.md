# Super Mario Galaxy 2: Wii Recomp

A static recompilation of Super Mario Galaxy 2 (USA, `SB4E01`) for Windows,
made with [wiikit](https://github.com/vs-sr-dev/wiikit): the game's PowerPC
code is translated to C++ and runs natively, with no emulator underneath.

**There is no game data here.** You need your own disc, and the game is built
from it on your PC: the built program contains the game's translated code, so
please don't share it.

This is an early version: it reaches the first galaxy, and nobody has played
past its start yet.

Version: see `VERSION`. State and log of the work: [docs/STATUS.md](docs/STATUS.md).

## Playing (Windows 10 or 11, 64 bits)

1. Download the zip from [Releases](https://github.com/mpolizel/SMG2WiiRecomp/releases)
   and extract it to a folder.
2. Open `SMG2WiiRecomp.exe` and choose your disc image (`.iso`, `.wbfs`,
   `.rvz` or `.wia`; American version, SB4E01).
3. It builds the game, once: about a minute on a fast PC, several on others.
   Nothing else needs to be installed. After that it opens the game directly.

It needs a graphics card with OpenGL 4.5. Windows may warn about an unknown
publisher: the program is not signed.

## Building from the source

MSYS2 clang64 with clang, cmake, ninja and SDL3, and Python 3. In Git
Bash (GitHub's source zip lacks wiikit, so clone instead):

```sh
git clone https://github.com/mpolizel/SMG2WiiRecomp.git
cd SMG2WiiRecomp
git -c core.autocrlf=false submodule update --init
git -C wiikit apply ../patches/wiikit-smg2.patch
export PYTHONUTF8=1 PATH=/c/msys64/clang64/bin:$PATH
```

1. Extract your disc into `build/extract` (main.dol's SHA-1 must be
   `7d79810889824edd01c4ff02624713060a69818c`).
2. Save `config/SB4E01/symbols.txt` from
   [Garigari](https://github.com/SMGCommunity/Garigari) as
   `build/ref/garigari_symbols.txt`, then:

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

(`python -m wiikit.recomp` finds wiikit in the project's folder: no install.)

`play.cmd` opens the game. `packaging/windows/package.sh` makes the release zip.
`tools/run.sh NAME SECONDS [options]` is the test run: no sound, no focus.

## Controls

| | Keyboard and mouse | Gamepad (Xbox names) |
|---|---|---|
| Move (Nunchuk stick) | WASD; Left Ctrl to walk | Left stick |
| Jump, confirm (A) | Space, Enter, left click | A |
| Spin (shake) | E, middle click | X, RB |
| Crouch (Z) | Left Shift | LT |
| Shoot Star Bits, back (B) | Right click, Backspace | RT, B |
| Camera behind Mario (C) | C | LB |
| Camera (D-pad) | Arrows | D-pad |
| Pointer | Mouse | Right stick; press it to centre |
| Plus / Minus | Tab / Q | Start / Back |

To change them, edit `build/keys.txt` (written at the first start). Esc pauses, F11 is fullscreen.

## Credits

wiikit (MIT); symbols from Garigari and JAudio2 knowledge from Petari, the
SMGCommunity decompilations (CC0). Not affiliated with Nintendo.
