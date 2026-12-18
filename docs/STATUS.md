# Status

## 0.0.6rc (2026-12-18)

Presents wait for the display's refresh (swap interval 1; `WIIKIT_VSYNC=0` as
before). With no wait, the driver showed each frame as soon as it was done,
and in full screen that tore: a player with an RTX 4080 SUPER saw it. Windowed,
the desktop's compositor waited anyway. Checked windowed: 60 frames a second,
16 to 17 ms between presents, as before. Not checked in full screen, where the
tearing was. HDR presents through DXGI's flip model, which does not tear.

## 0.0.5rc (2026-12-17)

EFB peeks no longer stop the game (`gx_efb_peek`). The game reads the picture
back almost every frame, for its lens flares; each read made the game wait
until the GPU had drawn everything, so the CPU and the GPU took turns. A player
with a GTX 1660 SUPER at x3 found it slow most of the time. Now only the first
peek waits; later ones read the last read-back, a frame or two old, and ask for
the next. Measured over 2 minutes of the prologue at x8 on an RTX 5070: the
game thread waited 4 to 6 ms a frame for read-backs, now 0, and the pictures
are the same. Not checked on a slower card, nor in a scene with the sun's lens
flare. `WIIKIT_EFB_WAIT=1` waits every time, as before.

## 0.0.4rc (2026-12-16)

Updates (`wiikit/runtime/update.cpp` finds, downloads and checks a release
against GitHub's SHA-256; `packaging/windows/launcher.cpp` puts it in place).
Checked from the packaged game, told it was 0.0.2rc: the notice, the page, the
download of the published 0.0.3rc, the swap, the build without the disc and the
start, with the save, the settings and the keys as they were. Checked too: a
damaged download, a missing file, no connection, a folder that cannot be written,
an incomplete package, a file held open (nothing is swapped), a version that
cannot be built (back to the old one), a skipped version, and a start by
RecompLauncher's variable (nothing is looked for). Not checked: a power cut in
the middle of the swap; the old files are then in `update\old`.

The rest is as in 0.0.3rc:

Works: boot, strap and title screens, save file created, file select, the
storybook prologue, the festival field, the Luma and the spin, Bowser's
attack, the castle square (the Lumas freed from their crystals, the Launch
Star), the flight, the galaxy select, and the first galaxy (Sky Station): its
intro, walking around Yoshi's house, a Goomba, a death and the restart. About
60 frames a second at internal resolution x6 on the title screen (RTX 5070).

Controls: keyboard and mouse, or a gamepad, as the Remote and the Nunchuk
(README). Checked with a virtual gamepad (`WIIKIT_VPAD`): with no input Mario
stands still, with the stick he walks both ways, jumps, crouches, and spins at
every shake 2 s apart.

A real Wii Remote (`wiimote.cpp`, 2026-12-16): RVL-CNT-01 with a MotionPlus and a
Nunchuk over Windows' Bluetooth, about 100 reports a second. Played by hand:
buttons, stick, pointer, spin and rumble. The gyroscopes' scale and signs were
checked against gravity through 12 s of turns. The menu pairs it
(`wiipair.cpp`), and so does `tools/wiimote-pair.cpp`;
`tools/wiimote-test.cpp` shows what is read; `WIIKIT_WIIMOTE=0` leaves it alone.
A Remote paired already is never forgotten unless the player asks: Windows lists
it as just seen even when it is off, and 0.0.2rc's pairing tool took that for an
answer and dropped the pairing.

`wiiboot.exe` is a windows program (`--subsystem,windows`): no console beside the
game. Started from a terminal it writes there; a redirection works as before.

Sound: voices (ADPCM, PCM), volumes, surround encoded in stereo and reverb are
mixed in `jaudio.cpp`, written from a disassembly of the game's DSP micro-code
(`tools/dspdis.py`). Checked on recordings (`WIIKIT_AUDIODUMP=x.wav`, levels by
`tools/wavinfo.py`): no clipping, no seams at the subframes; the prologue's
music follows its .ast for 40 s, channels in place, matching up to 0.99; 18 of
18 ADPCM samples decode to the values the disc gives for their loop points.
Nobody has listened to it yet. Silent: formats 32 and 33 (PCM in main memory;
not seen so far).

The menu (`menu.cpp`, `settings.cpp`): drawn by the runtime over the stopped game,
with a system font through GDI. A Remote's HOME opens it in place of the game's HOME menu,
whose way back to the Wii's menu only ends the game. Checked on silent runs with a virtual pad: every
page, a button bound again with its conflict removed, the settings kept.

Ultrawide (`smg2.cpp`, `install_wide`; `--aspect 43:18` for tests): the camera, the
clipping, the screen positions and the layouts. Pictures exactly as wide as the
screen stretch, every other one keeps its shape in the 16:9 middle. Checked from
the strap screen to Sky Station. Not checked: the telescope, the world map, game over.

HDR (`hdr.cpp`): the last pass draws to a half-float texture shared with Direct3D 11,
shown by an scRGB swap chain in a child window. Highlights rise only where their
surroundings are not bright, so white pages do not glare. `WIIKIT_HDR_TEST=1` with
`--dump` writes and measures what goes out: plain white stayed at 200 nits, lights
reached 440.

While the menu is open the game's sound fades out (`audio_hold`): the stopped game left
the AI repeating its last blocks. On a recording: 9 s of silence, no step at its ends.

Known: in full screen about one frame a second is shown late (33 ms between two
presents), with and without HDR; not in a window. `WIIKIT_PERF=1` tells the longest
time of each part of the loop. The cause is not known yet.
Also: once in a while a single pause of 0.3 to 0.8 s in SDL's event loop ("events" in that
log), seen while the window was otherwise idle; perhaps its search for controllers.

Not yet:
- Past the start of Sky Station: not played (the first Power Star and on).
- The game has not saved the progress of any test yet (it saves at a Power Star).
- Gamepads other than the Switch Pro Controller (played by hand over Bluetooth on
  2026-12-16, with its motion: `pad_sensor`). The second player's Remote.
- A Remote without a MotionPlus, with one inside, or with a sensor bar (its
  camera is left off); its speaker.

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
