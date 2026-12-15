"""Steers a run that goes on: python tools/pilot.py RUN_DIR COMMAND...

The run reads RUN_DIR/pad.txt (WIIKIT_VPAD=@pad.txt) and writes RUN_DIR/world.txt
(SMG2_WORLD=world.txt), as tools/live.sh starts it. Commands, in order:
  where               Mario, the camera and the stage
  near [R]            the objects within R of Mario, nearest first
  find TEXT           the objects with TEXT in their name
  go X Y Z [TOL]      walks there, jumping when stuck
  to TEXT [TOL]       walks to the object at that address, or the nearest with TEXT in its name
  pad "0:a=1 0.2:a=0" sends pad events and waits for the last
  jump, spin, talk    A; a shake; A
  wait S              lets S seconds pass
  skip S              presses A for S seconds (messages)
  shot                the newest frame's path
"""
import glob, math, os, sys, time

D = sys.argv[1]
def world():
    for _ in range(50):
        try:
            b = open(os.path.join(D, "world.txt"), "rb").read().split(b"\n"); break
        except OSError: time.sleep(0.02)
    else: raise SystemExit("no world.txt: no Mario yet")
    w = {"obj": []}
    for l in b:
        p = l.split(b" ", 6)
        if p[0] == b"obj" and len(p) == 7:
            w["obj"].append((p[1].decode(), p[2].decode(), tuple(map(float, p[3:6])), p[6].decode("cp932", "replace")))
        elif p[0] == b"stage": w["stage"] = p[1].decode("cp932", "replace")
        elif len(p) == 4: w[p[0].decode()] = tuple(map(float, p[1:4]))
        elif p[0] == b"pointer": w["pointer"] = tuple(map(float, p[1:3]))
    return w
def pad(s):
    with open(os.path.join(D, "pad.txt"), "a") as f: f.write(s + "\n")
    return max((float(t.split(":")[0]) for t in s.split()), default=0)
dot = lambda a, b: sum(x*y for x, y in zip(a, b))
sub = lambda a, b: tuple(x-y for x, y in zip(a, b))
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def unit(a):
    m = math.sqrt(dot(a, a)) or 1; return tuple(x/m for x in a)
def flat(v, up): k = dot(v, up); return tuple(x-k*u for x, u in zip(v, up))
FOES = ("クリボー", "パックン", "ノコノコ", "トゲ", "テレサ", "ハナチャン", "ガボン", "ボム兵", "キラー")
def go(target, tol=150, limit=40):
    """target: a point, or a function of the world"""
    t0 = time.time(); last = None; stuck = 0; side = 1; spun = 0
    while "mario" not in world(): time.sleep(0.5)
    while time.time() - t0 < limit:
        w = world(); m = w["mario"]; up = tuple(-x for x in w["gravity"])
        p = target(w) if callable(target) else target
        if p is None: pad("0:leftx=0,lefty=0"); print("target gone"); return False
        d = flat(sub(p, m), up); r = math.sqrt(dot(d, d))
        if r < tol: pad("0:leftx=0,lefty=0"); print("there: %.0f away, %.0f up" % (r, dot(sub(p, m), up))); return True
        f = unit(flat(w["camera"], up)); right = cross(f, up); d = unit(d)
        x, y = dot(d, right), dot(d, f)
        if last and math.dist(last, m) < 25: stuck += 1
        else: stuck = max(0, stuck - 1)
        last = m
        foe = [o for o in w["obj"] if any(k in o[3] for k in FOES) and math.dist(o[2], m) < 450]
        if foe and time.time() - spun > 1.0:          # an enemy close: a spin first
            spun = time.time(); pad("0:x=1 0.1:x=0")
        if stuck >= 3:
            a = side * 1.1; side = -side; stuck = 0
            x, y = x*math.cos(a) - y*math.sin(a), x*math.sin(a) + y*math.cos(a)
            pad("0:leftx=%.2f,lefty=%.2f 0.05:a=1 0.4:a=0" % (x, -y)); time.sleep(0.9)
        else: pad("0:leftx=%.2f,lefty=%.2f" % (x, -y)); time.sleep(0.25)
    pad("0:leftx=0,lefty=0"); w = world(); print("gave up at", w["mario"], "in", w["stage"]); return False
def shot(): fs = sorted(glob.glob(os.path.join(D, "shots", "*.png"))); return fs[-2] if len(fs) > 1 else None
def near(w, text): 
    c = [o for o in w["obj"] if text in o[3]]
    return min(c, key=lambda o: math.dist(o[2], w["mario"]), default=None)

a = sys.argv[2:]
def num(default):
    try: v = float(a[0]); a.pop(0); return v
    except (IndexError, ValueError): return default
while a:
    c = a.pop(0)
    if c == "where": w = world(); print(w.get("stage"), "mario", w.get("mario"), "gravity", w.get("gravity"), "camera", w.get("camera"), "pointer", w.get("pointer"), len(w["obj"]), "objects")
    elif c in ("near", "find"):
        r, t = (num(3000), "") if c == "near" else (1e9, a.pop(0)); w = world()
        for o in sorted(w["obj"], key=lambda o: math.dist(o[2], w["mario"])):
            if t in o[3] and math.dist(o[2], w["mario"]) < r: print("%6.0f" % math.dist(o[2], w["mario"]), *o)
    elif c == "go": p = (float(a.pop(0)), float(a.pop(0)), float(a.pop(0))); go(p, num(150))
    elif c == "to":
        t = a.pop(0); w0 = world(); o = next((q for q in w0["obj"] if q[0] == t), None) or near(w0, t)
        if not o: print("no", t); continue
        print("to", o); go(lambda w: next((q[2] for q in w["obj"] if q[0] == o[0]), None), num(150))
    elif c == "pad": time.sleep(pad(a.pop(0)) + 0.1)
    elif c in ("jump", "talk"): time.sleep(pad("0:a=1 0.3:a=0") + 0.2)
    elif c == "spin": time.sleep(pad("0:x=1 0.1:x=0") + 0.4)
    elif c == "wait": time.sleep(num(1))
    elif c == "skip":
        t = time.time() + num(5)
        while time.time() < t: time.sleep(pad("0:a=1 0.1:a=0") + 0.4)
    elif c == "shot": print(shot())
    else: raise SystemExit("what is " + c)
