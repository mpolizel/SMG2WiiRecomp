"""Who calls a function: python tools/callers.py ADDR|NAME ...  (bl and b, with names)"""
import bisect, sys
sys.path.insert(0, ".")
from wiikit import ppc
from wiikit.dol import Image
import struct
names = {}
for l in open("build/names.tsv", encoding="utf-8").read().splitlines()[1:]:
    p = l.split("\t"); names[int(p[0], 16)] = p[5]
starts = sorted(names); by = {n: a for a, n in names.items()}
img = Image("build/extract/sys/main.dol")
want = {}
for x in sys.argv[1:]:
    want[by.get(x) or int(x, 16)] = x
for s in img.text_segments():
    for k in range(0, len(s.data) - 3, 4):
        w = struct.unpack_from(">I", s.data, k)[0]
        if w >> 26 == 18:
            d = w & 0x3FFFFFC
            if d & 0x2000000: d -= 0x4000000
            a = s.vaddr + k; t = (d if w & 2 else a + d) & 0xFFFFFFFF
            if t in want:
                o = starts[bisect.bisect_right(starts, a) - 1]
                print(f"{want[t]:24} <- {a:08X} {names[o]}+{a-o:#x}")
