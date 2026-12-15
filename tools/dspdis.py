"""Disassembles a GameCube/Wii DSP micro-code (big-endian words), one
instruction a line:  python tools/dspdis.py ucode.bin [first] [count]"""
import struct, sys

R = ("ar0 ar1 ar2 ar3 ix0 ix1 ix2 ix3 wr0 wr1 wr2 wr3 st0 st1 st2 st3 ac0.h ac1.h config sr prod.l prod.m1 "
     "prod.h prod.m2 ax0.l ax1.l ax0.h ax1.h ac0.l ac1.l ac0.m ac1.m").split()
CC = "ge l g le nz z nc c x8 x9 xa xb lnz lz o ''".split()
IO = {0xFFC9: "DSCR", 0xFFCB: "DSBL", 0xFFCD: "DSPA", 0xFFCE: "DSMAH", 0xFFCF: "DSMAL", 0xFFD1: "ACFMT", 0xFFD3: "ACDRAW",
      0xFFD4: "ACSAH", 0xFFD5: "ACSAL", 0xFFD6: "ACEAH", 0xFFD7: "ACEAL", 0xFFD8: "ACCAH", 0xFFD9: "ACCAL", 0xFFDA: "ACPDS",
      0xFFDB: "ACYN1", 0xFFDC: "ACYN2", 0xFFDD: "ACDSAMP", 0xFFDE: "ACGAN", 0xFFDF: "ACIN", 0xFFEF: "AMDM", 0xFFFB: "DIRQ",
      0xFFFC: "DMBH", 0xFFFD: "DMBL", 0xFFFE: "CMBH", 0xFFFF: "CMBL"}


def m(a): return IO.get(a, f"@{a:04X}")
def ext(x):
    if x < 4: return ""
    k = x & 3
    if x < 8: return f" : dr ar{k}"
    if x < 12: return f" : ir ar{k}"
    if x < 16: return f" : nr ar{k}"
    if x < 32: return f" : mv {R[0x18 + (x >> 2 & 3)]}, {R[0x1C + k]}"
    if x < 64: return f" : s{'n' if x & 4 else ''} [ar{k}], {R[0x1C + (x >> 3 & 3)]}"
    if x < 128: return f" : l{'n' if x & 4 else ''} {R[0x18 + (x >> 3 & 7)]}, [ar{k}]"
    if x < 0xC0:
        mod = ("", "n", "m", "nm")[x >> 2 & 3]
        n, a = R[0x18 + (x >> 4 & 3)], R[0x1E + (x & 1)]
        return f" : sl{mod} [ar0]<-{a}, {n}<-[ar3]" if x & 2 else f" : ls{mod} {n}<-[ar0], [ar3]<-{a}"
    mod = ("", "n", "m", "nm")[x >> 2 & 3]
    if k == 3: return f" : ldax{mod} ax{x >> 4 & 1}.h<-[ar{x >> 5 & 1}], ax{x >> 4 & 1}.l<-[ar3]"
    return f" : ld{mod} {R[0x18 + 2 * (x >> 5 & 1)]}<-[ar{k}], {R[0x19 + 2 * (x >> 4 & 1)]}<-[ar3]"


def dis(w, i):
    """-> text, length"""
    o = w[i]; n = w[i + 1] if i + 1 < len(w) else 0
    r5 = R[o & 31]; h = o >> 8; d = h & 1; acm = f"ac{d}.m"
    if o < 0x1000:
        if o == 0: return "nop", 1
        if o == 0x21: return "halt", 1
        if 4 <= o < 0x14 + 12:
            return (f"{('', 'dar', 'iar', 'subarn')[o >> 2]} ar{o & 3}" if o < 16 else f"addarn ar{o & 3}, ix{o >> 2 & 3}"), 1
        k = o & 0xFFE0
        if k == 0x40: return f"loop {r5}", 1
        if k == 0x60: return f"bloop {r5}, {n:04X}", 2
        if k == 0x80: return f"lri {r5}, #{n:04X}", 2
        if k == 0xC0: return f"lr {r5}, {m(n)}", 2
        if k == 0xE0: return f"sr {m(n)}, {r5}", 2
        if o & 0xFEF0 == 0x210: return f"ilrr{('', 'd', 'i', 'n')[o >> 2 & 3]} {acm}, [ar{o & 3}]", 1
        if o == 0x2FF: return "rti", 1
        if o & 0xFFF0 == 0x270: return f"if{CC[o & 15]}", 1
        if o & 0xFFF0 == 0x290: return f"j{CC[o & 15].strip(chr(39)) or 'mp'} {n:04X}", 2
        if o & 0xFFF0 == 0x2B0: return f"call{CC[o & 15].strip(chr(39))} {n:04X}", 2
        if o & 0xFFF0 == 0x2D0: return f"ret{CC[o & 15].strip(chr(39))}", 1
        if o == 0x2CA: return "lsrn", 1
        if o == 0x2CB: return "asrn", 1
        imm = {0x200: "addi", 0x220: "xori", 0x240: "andi", 0x260: "ori", 0x280: "cmpi", 0x2A0: "tclr", 0x2C0: "tset"}
        if o & 0xFEFF in imm: return f"{imm[o & 0xFEFF]} {acm}, #{n:04X}", 2
        s8 = (o & 255) - 256 * (o >> 7 & 1)
        if h in (4, 5): return f"addis ac{d}, #{s8}", 1
        if h in (6, 7): return f"cmpis ac{d}, #{s8}", 1
        if h >= 8: return f"lris {R[0x18 + (h & 7)]}, #{s8}", 1
        return f".word {o:04X}", 1
    if o < 0x2000:
        if h == 0x10: return f"loopi {o & 255}", 1
        if h == 0x11: return f"bloopi {o & 255}, {n:04X}", 2
        if h in (0x12, 0x13): return f"{('sbclr', 'sbset')[d]} sr.{6 + (o & 7)}", 1
        if h in (0x14, 0x15):
            v = o & 63; k = o >> 6 & 3
            return f"{('lsl', 'lsr', 'asl', 'asr')[k]} ac{d}, {64 - v if k & 1 else v}", 1
        if h == 0x16: return f"si {m(0xFF00 | o & 255)}, #{n:04X}", 2
        if h == 0x17: return f"{'call' if o & 16 else 'j'}r{CC[o & 15].strip(chr(39))} {R[o >> 5 & 7]}", 1
        if h < 0x1C:
            return f"{('srr' if o & 0x200 else 'lrr')}{('', 'd', 'i', 'n')[o >> 7 & 3]} " + (
                f"[ar{o >> 5 & 3}], {r5}" if o & 0x200 else f"{r5}, [ar{o >> 5 & 3}]"), 1
        return f"mrr {R[o >> 5 & 31]}, {r5}", 1
    if o < 0x3000:
        a = o & 255; a = 0xFF00 | a if a & 0x80 else a
        return (f"srs [{m(a) if a > 255 else 'cr:%02X' % a}], {R[0x18 + (h & 7)]}" if o & 0x800 else f"lrs {R[0x18 + (h & 7)]}, [{m(a) if a > 255 else 'cr:%02X' % a}]"), 1
    if o < 0x4000:
        s = h >> 1 & 1; x = ext(o & 127); k = h & 0xE; b = o >> 7 & 1; ax = f"ax{s}.h"; nm = f"ac{1 - d}.m"
        if not b:
            t = {0: "xorr", 2: "xorr", 4: "andr", 6: "andr", 8: "orr", 10: "orr"}.get(k)
            if t: return f"{t} {acm}, {ax}{x}", 1
            return f"{'andc' if k == 12 else 'orc'} {acm}, {nm}{x}", 1
        if k == 0: return f"xorc {acm}, {nm}{x}", 1
        if k == 2: return f"not {acm}{x}", 1
        if k < 12: return f"{'lsrnrx' if k < 8 else 'asrnrx'} ac{d}, {ax}{x}", 1
        return f"{'lsrnr' if k == 12 else 'asrnr'} ac{d}, {nm}{x}", 1
    x = ext(o & 255); s = h >> 1 & 1; hi = h >> 4
    if hi < 8:
        src = R[0x18 + (h >> 1 & 3)]
        base = {4: "add", 5: "sub", 6: "mov"}.get(hi)
        if base:
            if not h & 8: return f"{base}r ac{d}, {src}{x}", 1
            if not h & 4: return f"{base}ax ac{d}, ax{s}{x}", 1
            return (f"{base} ac{d}, ac{1 - d}{x}" if not s else f"{base}p ac{d}{x}"), 1
        if not h & 12: return f"addaxl ac{d}, ax{s}.l{x}", 1
        return f"{('incm', 'inc', 'decm', 'dec', 'neg', 'movnp')[(h >> 1 & 7) - 2]} ac{d}{x}", 1
    if hi == 8:
        t = {0: "nx", 8: "nx", 1: "clr ac0", 9: "clr ac1", 2: "cmp", 3: "mul ax1.h,ax1.h", 4: "clrp", 5: "tstprod", 6: "tst ax0.h",
             7: "tst ax1.h", 10: "m2", 11: "m0", 12: "clr15", 13: "set15", 14: "set16", 15: "set40"}
        return t[h & 15] + x, 1
    mv = lambda: ("", "", f"; ac{d}=prod&~FFFF", f"; ac{d}=prod&~FFFF", f"; ac{d}+=prod", f"; ac{d}+=prod", f"; ac{d}=prod", f"; ac{d}=prod")[h & 7]
    if hi == 9:
        if h & 7 == 1: return f"asr16 ac{h >> 3 & 1}{x}", 1
        a = h >> 3 & 1; return f"mul ax{a}.l, ax{a}.h{mv()}{x}", 1
    if hi in (10, 11):
        if h & 7 == 1: return f"{'abs' if hi == 10 else 'tst'} ac{h >> 3 & 1}{x}", 1
        return f"mulx ax0.{'h' if h & 16 else 'l'}, ax1.{'h' if h & 8 else 'l'}{mv()}{x}", 1
    if hi in (12, 13):
        if h & 7 == 1: return f"cmpar ac{h >> 4 & 1}.m, ax{h >> 3 & 1}.h{x}", 1
        return f"mulc ac{h >> 4 & 1}.m, ax{h >> 3 & 1}.h{mv()}{x}", 1
    if hi == 14:
        op = "madd" if not h & 4 else "msub"
        if h & 8: return f"{op}c ac{s}.m, ax{d}.h{x}", 1
        return f"{op}x ax0.{'hl'[not s]}, ax1.{'hl'[not d]}{x}", 1
    t = [f"lsl16 ac{d}", f"madd ax{d}.l, ax{d}.h", f"lsr16 ac{d}", f"msub ax{d}.l, ax{d}.h", f"addpaxz ac{d}, ax0", f"addpaxz ac{d}, ax1",
         f"clrl ac{d}", f"movpz ac{d}"]
    return t[h >> 1 & 7] + x, 1


if __name__ == "__main__":
    b = open(sys.argv[1], "rb").read()
    w = struct.unpack(f">{len(b) // 2}H", b)
    i = int(sys.argv[2], 16) if len(sys.argv) > 2 else 0
    e = min(len(w), i + int(sys.argv[3], 16)) if len(sys.argv) > 3 else len(w)
    while i < e:
        t, n = dis(w, i)
        print(f"{i:04X} {t}")
        i += n
