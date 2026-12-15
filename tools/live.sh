#!/bin/sh
# A test run to steer while it goes (tools/pilot.py): tools/live.sh NAME SECONDS [options]
root=$(cd "$(dirname "$0")/.." && pwd); d="$root/build/runs/$1"; mkdir -p "$d"; : > "$d/pad.txt"
WIIKIT_VPAD=@pad.txt SMG2_WORLD=world.txt exec sh "$root/tools/run.sh" "$@" --dump shots --dump-every 30
