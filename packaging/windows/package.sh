#!/bin/bash
# The Windows package: dist/SMG2WiiRecomp-vX-Windows-x64.zip. No game data and
# no translated game code go in it: setup.py builds the game on the player's PC.
#   packaging/windows/package.sh     (MSYS2 clang64; WINPYTHON = a Python 3.14+ folder;
#                                     build/names.tsv from tools/names.py)
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd); cd "$root"
export PATH=/c/msys64/clang64/bin:$PATH PYTHONUTF8=1
C=/c/msys64/clang64; py=${WINPYTHON:?a Python 3.14+ folder}
version=$(tr -d '\r\n' < VERSION); name=SMG2WiiRecomp-v$version-Windows-x64
out=$root/dist/$name; [ -e "$out" ] && rm -r "$out"; mkdir -p "$out"/data/{runtime,dll,python,clang/{bin,include,lib}} "$out/licenses"
d=$out/data

# the recompiler, the runtime's headers, the names
mkdir -p "$d/wiikit/recomp" "$d/wiikit/runtime"
cp wiikit/*.py "$d/wiikit/"; cp wiikit/recomp/*.py "$d/wiikit/recomp/"
cp wiikit/runtime/{ppc.h,mem.h,hooks.txt} "$d/wiikit/runtime/"
cp build/names.tsv tools/smg2-hooks.txt "$here/setup.py" "$d/"

# the runtime, built here: our code and wiikit's only
src="core mem rso os hw gx ios sysconf disc boot wpad wiimote wiipair ax jaudio audio video hdr menu settings update gxshader gxtex wiiboot"
flags="-O1 -std=gnu++20 -w -ffile-prefix-map=$(cygpath -m "$root")=. -I$(cygpath -m "$root")/wiikit/runtime"
pids=
for s in $src; do clang++ $flags -c "wiikit/runtime/$s.cpp" -o "$d/runtime/rt_$s.o" & pids+=" $!"; done
clang++ $flags -c tools/smg2.cpp -o "$d/runtime/smg2.o" & pids+=" $!"
for p in $pids; do wait "$p"; done
(cd "$here" && windres app.rc -O coff -o "$d/runtime/app.o"
 clang++ -O2 -std=gnu++20 -static -s -municode -mwindows launcher.cpp "$(cygpath -m "$d/runtime/app.o")" -lcomdlg32 -o "$(cygpath -m "$out/SMG2WiiRecomp.exe")")
clang++ -O2 -std=gnu++20 -static -s -Iwiikit/runtime tools/wiimote-pair.cpp wiikit/runtime/wiipair.cpp -o "$out/Pair Wii Remote.exe"
cp $C/lib/libSDL3.dll.a "$d/runtime/"

# a program and the clang64 libraries it needs
deps() { ldd "$1" | awk '/\/clang64\/bin\//{print $3}' | sort -u; }
cp $C/bin/SDL3.dll $(deps $C/bin/SDL3.dll) "$d/dll/"
cp $C/bin/{clang++.exe,ld.lld.exe} $(deps $C/bin/clang++.exe) $(deps $C/bin/ld.lld.exe) "$d/clang/bin/"

# only the headers the translated code includes, and the libraries of the link
printf '#include "ppc.h"\n#include <cstddef>\n' > "$d/h.cpp"
clang++ -O1 -std=gnu++20 -Iwiikit/runtime -M "$(cygpath -m "$d/h.cpp")" | tr -d '\\\r' | tr ' ' '\n' | grep -i 'clang64' | while read -r h; do
  h=$(realpath "$(cygpath -u "$h")"); rel=${h#"$C"/}; mkdir -p "$d/clang/$(dirname "$rel")"; cp "$h" "$d/clang/$rel"
done
rm "$d/h.cpp"
for l in crt2.o crtbegin.o crtend.o libc++.a libc++abi.a libunwind.a libmingw32.a libmingwex.a libmoldname.a libmsvcrt.a libucrt.a \
         libadvapi32.a libshell32.a libuser32.a libkernel32.a libwinmm.a libpthread.a libwinpthread.a libntdll.a; do
  [ -e "$C/lib/$l" ] && cp "$C/lib/$l" "$d/clang/lib/" || echo "no $l"
done
rt=$(realpath "$(cygpath -u "$(clang++ -print-libgcc-file-name)")"); rel=${rt#"$C"/}
mkdir -p "$d/clang/$(dirname "$rel")"; cp "$rt" "$d/clang/$rel"

# Python, without what setup.py and wiikit never use
cp "$py"/{python.exe,python3*.dll,vcruntime140*.dll} "$d/python/"; rm -f "$d"/python/python3*t.dll
mkdir "$d/python/DLLs"; cp "$py"/DLLs/{_bz2,_lzma,_zstd,_ctypes,_hashlib}.pyd "$py"/DLLs/{libffi-8,libcrypto-3,zlib1}.dll "$d/python/DLLs/"
(cd "$py/Lib" && tar cf - --exclude=__pycache__ --exclude=./site-packages --exclude=./test --exclude=./idlelib --exclude=./tkinter \
  --exclude=./ensurepip --exclude=./turtledemo --exclude=./pydoc_data --exclude=./lib2to3 --exclude=./unittest --exclude=./sqlite3 .) \
  | (mkdir "$d/python/Lib" && cd "$d/python/Lib" && tar xf -)

# papers
cp VERSION recomplauncher.json "$out/"; sed "s/@VERSION@/$version/" "$here/README.txt" | sed 's/$/\r/' > "$out/README.txt"
cp LICENSE "$out/licenses/SMG2WiiRecomp.txt"; cp wiikit/LICENSE "$out/licenses/wiikit.txt"; cp "$py/LICENSE.txt" "$out/licenses/Python.txt"
for p in clang clang-libs llvm llvm-libs lld compiler-rt libc++ libc++-runtime libunwind crt headers winpthreads libwinpthread SDL3 libffi libiconv libxml2 zlib zstd; do
  [ -d "$C/share/licenses/$p" ] && cp -r "$C/share/licenses/$p" "$out/licenses/" || echo "no licence folder for $p"
done
(cd dist && rm -f "$name.zip" && "$py/python.exe" -c "
import os, sys, zipfile
n = sys.argv[1]
with zipfile.ZipFile(n + '.zip', 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for d, _, fs in os.walk(n):
        for f in sorted(fs): z.write(os.path.join(d, f))
" "$name" && sha256sum "$name.zip" > "$name.zip.sha256")
du -sh "$out"; ls -la dist/*.zip
