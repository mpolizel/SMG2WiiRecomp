"""A contact sheet of a run's frames, alpha dropped: python tools/sheet.py RUN_DIR [COLS] [first] [last]"""
import glob, os, struct, sys, zlib

def read(p):
    b = open(p, "rb").read(); i = 8; z = b""
    while i < len(b):
        n, t = struct.unpack(">I4s", b[i:i+8]); d = b[i+8:i+8+n]; i += 12 + n
        if t == b"IHDR": w, h, bd, ct = struct.unpack(">IIBB", d[:10])
        if t == b"IDAT": z += d
    bpp = {2: 3, 6: 4}[ct]; raw = zlib.decompress(z); st = w * bpp; rows = []; prev = bytearray(st)
    for y in range(h):
        f = raw[y*(st+1)]; r = bytearray(raw[y*(st+1)+1:(y+1)*(st+1)])
        if f == 1:
            for x in range(bpp, st): r[x] = (r[x] + r[x-bpp]) & 255
        elif f == 2: r = bytearray((a + c) & 255 for a, c in zip(r, prev))
        elif f: raise SystemExit(f"filter {f}")
        rows.append(r); prev = r
    return w, h, bpp, rows

def main():
    d = sys.argv[1]; cols = int(sys.argv[2]) if len(sys.argv) > 2 else 4
    fs = sorted(glob.glob(os.path.join(d, "shots", "*.png")))
    if len(sys.argv) > 4: fs = fs[int(sys.argv[3]):int(sys.argv[4])]
    W, H = (320, 180) if cols > 1 else (960, 540); out = []
    for k in range(0, len(fs), cols):
        band = [bytearray(W*cols*3) for _ in range(H)]
        for c, f in enumerate(fs[k:k+cols]):
            w, h, bpp, rows = read(f)
            for y in range(H):
                r = rows[y*h//H]
                for x in range(W):
                    s = (x*w//W)*bpp; o = (c*W+x)*3; band[y][o:o+3] = r[s:s+3]
        out += band
    raw = b"".join(b"\0" + bytes(r) for r in out)
    ch = lambda t, b: struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
    p = os.path.join(d, "sheet.png")
    open(p, "wb").write(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", struct.pack(">IIBBBBB", W*cols, len(out), 8, 2, 0, 0, 0)) + ch(b"IDAT", zlib.compress(raw)) + ch(b"IEND", b""))
    print(p, len(fs), "frames")
main()
