#!/bin/sh
# A test run: no sound, no focus, its own process only.
#   tools/run.sh NAME SECONDS [wiiboot options...]   -> build/runs/NAME/{out,err}.txt, shots/
# The saves are build/nand-test (a copy of build/nand at first), never the ones being played.
root=$(cd "$(dirname "$0")/.." && pwd); name=$1; secs=$2; shift 2
export PATH=/c/msys64/clang64/bin:$PATH SDL_WINDOW_ACTIVATE_WHEN_SHOWN=0 WIIKIT_WIIMOTE=0
d="$root/build/runs/$name"; mkdir -p "$d/shots"; cd "$d" || exit 1
[ -d ../../nand-test ] || cp -r ../../nand ../../nand-test
timeout $((secs + 40)) ../../recomp-build/wiiboot.exe ../../extract --symbols ../../recomp/symbols.tsv \
    --nand ../../nand-test --no-audio --quit-after "$secs" "$@" > out.txt 2> err.txt
echo "exit $?"
