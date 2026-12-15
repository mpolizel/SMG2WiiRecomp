"""What a 16-bit stereo WAV holds, second by second: level of each channel,
peak, clipped samples, jumps. Without ears:  python tools/wavinfo.py x.wav"""
import array, math, struct, sys
b = open(sys.argv[1], "rb").read(); at = b.index(b"data") + 8
rate = struct.unpack_from("<I", b, 24)[0]
s = array.array("h", b[at:at + (len(b) - at) // 4 * 4])
print("rate", rate, "seconds", round(len(s) / 2 / rate, 1))
for t in range(0, len(s) // 2 // rate, int(sys.argv[2]) if len(sys.argv) > 2 else 5):
    l, r = s[2 * t * rate:2 * (t + 1) * rate:2], s[2 * t * rate + 1:2 * (t + 1) * rate:2]
    rms = [math.sqrt(sum(x * x for x in c) / len(c)) for c in (l, r)]
    clip = sum(abs(x) >= 32767 for x in l) + sum(abs(x) >= 32767 for x in r)
    jump = max(abs(a - b) for a, b in zip(l, l[1:]))
    cor = sum(a * b for a, b in zip(l, r)) / (rms[0] * rms[1] * len(l) or 1)
    print(f"{t:4}s  L {rms[0]:7.0f}  R {rms[1]:7.0f}  peak {max(map(abs, l + r)):6}  clipped {clip:4}  biggest step {jump:6}  L/R {cor:5.2f}")
