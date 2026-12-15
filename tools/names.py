"""Garigari's symbols.txt (decomp-toolkit format) -> build/names.tsv for wiikit.

    python tools/names.py build/ref/garigari_symbols.txt [--out build/names.tsv]

Source: github.com/SMGCommunity/Garigari, config/SB4E01/symbols.txt (CC0), for
the very executable of the USA disc (main.dol sha1 7d79810889824edd...).
tools/names-manual.tsv (addr, name, evidence) wins over it: the functions the
runtime hooks that the decompilation has not named yet.
"""
import argparse
import os
import re

LINE = re.compile(r"^(\S+) = \.\w+:0x([0-9A-F]{8}); // type:(\w+)(?: size:0x([0-9A-F]+))?")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("symbols")
    ap.add_argument("--out", default="build/names.tsv")
    a = ap.parse_args()
    rows = {}
    with open(a.symbols, encoding="utf-8") as f:
        for line in f:
            m = LINE.match(line)
            if m and m[3] == "function":
                rows[int(m[2], 16)] = (int(m[4] or "0", 16), m[1])
    manual = os.path.join(os.path.dirname(__file__), "names-manual.tsv")
    n = 0
    if os.path.exists(manual):
        with open(manual, encoding="utf-8") as f:
            for line in f:
                p = line.rstrip("\n").split("\t")
                if len(p) >= 2 and not line.startswith("#"):
                    addr = int(p[0], 16)
                    rows[addr] = (rows.get(addr, (0, ""))[0], p[1])
                    n += 1
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("addr\tsize\tbind\ttype\tsection\tname\tdemangled\n")
        for addr, (size, name) in sorted(rows.items()):
            f.write(f"{addr:08x}\t{size}\t1\t2\t.text\t{name}\t\n")
    print(f"{len(rows)} functions ({n} by hand) -> {a.out}")


if __name__ == "__main__":
    main()
