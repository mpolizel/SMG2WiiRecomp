# Status

## 0.0.1rc (2026-12-14)

Works: boot, strap and title screens, save file created, file select, the
storybook prologue, the festival field, the Luma and the spin, Bowser's
attack, the castle square (the Lumas freed from their crystals, the Launch
Star), the flight, the galaxy select, and the first galaxy (Sky Station): its
intro, walking around Yoshi's house, a Goomba, a death and the restart. About
60 frames a second at internal resolution x1 (RTX 5070).

Controls: keyboard and mouse, or a gamepad, as the Remote and the Nunchuk
(README). Checked with a virtual gamepad (`WIIKIT_VPAD`): with no input Mario
stands still, with the stick he walks both ways, jumps, crouches, and spins at
every shake 2 s apart.

Sound: voices (ADPCM, PCM), volumes, surround encoded in stereo and reverb are
mixed in `jaudio.cpp`, written from a disassembly of the game's DSP micro-code
(`tools/dspdis.py`). Checked on recordings (`WIIKIT_AUDIODUMP=x.wav`, levels by
`tools/wavinfo.py`): no clipping, no seams at the subframes; the prologue's
music follows its .ast for 40 s, channels in place, matching up to 0.99; 18 of
18 ADPCM samples decode to the values the disc gives for their loop points.
Nobody has listened to it yet. Silent: formats 32 and 33 (PCM in main memory;
not seen so far).

Not yet:
- Past the start of Sky Station: not played (the first Power Star and on).
- The game has not saved the progress of any test yet (it saves at a Power Star).
- A real gamepad: not tried, only the virtual one. The second player's Remote.

## The Windows package (`packaging/windows`)

The built program contains the game's translated code, so it is never
published. The zip has the recompiler, the runtime already compiled, and the
parts of Python and clang it needs; `SMG2WiiRecomp.exe` runs `setup.py`, which
extracts the player's disc, translates and compiles it. Checked with an RVZ,
only Windows on the PATH, in a folder with spaces and accents: 61 s with 20
threads. The ISO, WBFS and WIA paths of the setup were not tried.

## What was changed in wiikit (`patches/wiikit-smg2.patch`)

- `jaudio.cpp`, `hw.cpp`: JAudio's micro-code, protocol and mixer. The driver's music streamer
  reads back each voice's samples left (+0x74) and address (+0x70), and edits
  the former: it is kept in the voice itself.
- `gxshader.cpp`, `video.cpp`, `gx.cpp`: Z textures. The game clears the depth
  of each frame with a quad whose depth comes from a texture; without it the
  quad wrote 0 and hid the whole 3D world behind it.
- `disc.cpp`: Windows' C library opens 512 files at most by default. Past
  that, files read as zeros and the game stopped in `DVDReadPrio`.
- `rso.cpp`: `RSOUnLinkList` is optional.
- `video.cpp`: the `[Gamepad]` section of the key file (the first pad as Remote
  and Nunchuk, its right stick the pointer), default keys for a Nunchuk game,
  `WIIKIT_VPAD`, and C, Z and the stick (`%x,y`) in `WIIKIT_PAD`.
- `wpad.cpp`: `wpad_set_sample_rate`. The game tells a spin by comparing
  acceleration samples 20 apart at 200 a second; one a frame made it late and
  lost the next ones.

## Tools for test runs

- `tools/run.sh NAME SECONDS`: silent, unfocused, on `build/nand-test` (a copy of the saves).
- `tools/live.sh NAME SECONDS` + `tools/pilot.py build/runs/NAME ...`: a run steered while it
  goes. The game layer writes `world.txt` (`SMG2_WORLD`: stage, Mario, gravity, camera,
  pointer, every object with its name and position); the pilot walks Mario to a point or an
  object, spins at enemies, presses buttons through `pad.txt` (`WIIKIT_VPAD=@FILE`).
  `tools/route-sky-station.sh NAME` goes from the title to the first galaxy.
