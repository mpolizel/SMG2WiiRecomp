"""Builds the game from the player's own disc, inside the extracted package.

    data/python/python.exe data/setup.py [DISC] [--no-pause | --prepare]

--prepare is for a launcher: "progress 0.4 Text" lines, no question, and
nothing done again when the game is already built for this version.

game/extract comes from the disc, data/work is the translated C++ and its
objects (removed at the end), game/wiiboot.exe is the result. Nothing is sent
anywhere and nothing outside the package's folder is written.
"""
import concurrent.futures as cf
import ctypes
import hashlib
import os
import shutil
import subprocess
import sys
import time

DATA = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(DATA)
GAME = os.path.join(ROOT, "game")
EXTRACT = os.path.join(GAME, "extract")
WORK = os.path.join(DATA, "work")
DOL_SHA1 = "7d79810889824edd01c4ff02624713060a69818c"
CLANG = os.path.join(DATA, "clang", "bin", "clang++.exe")
sys.path.insert(0, DATA)


class Stop(Exception):
    """A problem the player can act on."""


class WrongDisc(Stop):
    """Another file than the disc asked for."""


class WindowsAES:
    """AES-128-CBC from Windows (bcrypt.dll), in pycryptodome's shape, for wiikit.aes."""
    MODE_CBC = 2

    class _Cipher:
        def __init__(self, key, iv):
            self.key, self.iv = bytes(key), bytes(iv)

        def decrypt(self, data):
            b, data = WindowsAES.b, bytes(data)
            h = ctypes.c_void_p()
            if b.BCryptGenerateSymmetricKey(WindowsAES.alg, ctypes.byref(h), None, 0, self.key, len(self.key), 0):
                raise OSError("BCryptGenerateSymmetricKey")
            iv = ctypes.create_string_buffer(self.iv, 16)
            out, n = ctypes.create_string_buffer(len(data)), ctypes.c_ulong()
            r = b.BCryptDecrypt(h, data, len(data), None, iv, 16, out, len(data), ctypes.byref(n), 0)
            b.BCryptDestroyKey(h)
            if r:
                raise OSError("BCryptDecrypt")
            return out.raw

    @classmethod
    def open(cls):
        p, u = ctypes.c_void_p, ctypes.c_ulong
        cls.b = b = ctypes.WinDLL("bcrypt")
        b.BCryptGenerateSymmetricKey.argtypes = [p, p, p, u, ctypes.c_char_p, u, u]
        b.BCryptDecrypt.argtypes = [p, ctypes.c_char_p, u, p, p, u, p, u, p, u]
        b.BCryptDestroyKey.argtypes = [p]
        b.BCryptSetProperty.argtypes = [p, ctypes.c_wchar_p, p, u, u]
        cls.alg = p()
        mode = ctypes.create_unicode_buffer("ChainingModeCBC")
        if (b.BCryptOpenAlgorithmProvider(ctypes.byref(cls.alg), ctypes.c_wchar_p("AES"), None, 0)
                or b.BCryptSetProperty(cls.alg, "ChainingMode", mode, ctypes.sizeof(mode), 0)):
            raise OSError("Windows has no AES")
        return cls

    @classmethod
    def new(cls, key, mode, iv):
        return cls._Cipher(key, iv)


PREPARE = "--prepare" in sys.argv


def progress(text, done=None):
    """done: how far the whole build is, 0 to 1."""
    if not PREPARE:
        print("\r    " + text.ljust(60), end="", flush=True)
    elif done is not None:
        print(f"progress {done:.3f} {text}", flush=True)


def step(n, text, done):
    progress(text, done) if PREPARE else print(f"[{n}/4] {text}")


def newline():
    if not PREPARE:
        print()


def extract(path):
    from wiikit import aes, disc
    aes._AES = WindowsAES.open()
    if not os.path.isfile(path):
        raise WrongDisc(f"There is no file {path}")
    try:
        h = disc.header(disc.open_disc(path))
    except (Exception, SystemExit) as e:
        raise WrongDisc(f"This file is not a Wii disc image that can be read ({e}).")
    if not h["game_id"].isalnum():
        raise WrongDisc("This file is not a Wii disc image.")
    if h["game_id"] != "SB4E01":
        raise WrongDisc(f"This is '{h['title']}' ({h['game_id']}). Only the American disc of "
                   "Super Mario Galaxy 2 (SB4E01) works for now.")
    if shutil.disk_usage(ROOT).free < 3 << 30:
        raise Stop("There is not enough free space: about 3 GB are needed while building.")
    new = EXTRACT + ".new"
    shutil.rmtree(new, ignore_errors=True)
    n = 0

    def log(_):
        nonlocal n
        n += 1
        if n % 20 == 0:
            progress(f"Reading the disc: {n} files" if PREPARE else f"{n} files", min(0.28, n / 20000))
    disc.extract(path, new, log=log)
    progress(f"{n - 1} files")
    newline()
    with open(os.path.join(new, "sys", "main.dol"), "rb") as f:
        if hashlib.sha1(f.read()).hexdigest() != DOL_SHA1:
            shutil.rmtree(new)
            raise WrongDisc("This disc's program is not the known one: the image is modified or damaged.")
    os.rename(new, EXTRACT)


def call(args, cwd=DATA):
    r = subprocess.run(args, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       creationflags=subprocess.CREATE_NO_WINDOW)
    if r.returncode:
        raise RuntimeError(f"{os.path.basename(args[0])} failed ({r.returncode}):\n"
                           + r.stdout.decode("utf-8", "replace")[-4000:])


def jobs():
    class Mem(ctypes.Structure):
        _fields_ = [("size", ctypes.c_ulong), ("load", ctypes.c_ulong)] + [
            (n, ctypes.c_ulonglong) for n in ("phys", "avail", "a", "b", "c", "d", "e")]
    m = Mem(size=ctypes.sizeof(Mem))
    ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m))
    return max(1, min(os.cpu_count() or 2, int(m.avail // (600 << 20))))     # 600 MB for each compiler


def build():
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK)
    mod = os.path.join(EXTRACT, "files", "ModuleData")
    # run as a child: the recompiler keeps a lot of memory that the compilers need
    code = f"import sys, runpy; sys.path.insert(0, {DATA!r}); runpy.run_module('wiikit.recomp', run_name='__main__')"
    call([sys.executable, "-I", "-X", "utf8", "-c", code, os.path.join(EXTRACT, "sys", "main.dol"),
          "--out", os.path.join(WORK, "cpp"), "--symbols", "names.tsv", "--hooks", "smg2-hooks.txt",
          "--sel", os.path.join(mod, "product.sel"), "--rso", os.path.join(mod, "HomeButtonMenuWrapperRSO.rso")])
    src = [f for f in sorted(os.listdir(os.path.join(WORK, "cpp"))) if f.endswith(".cpp")]
    n = jobs()
    step(3, "Compiling the game" if PREPARE else f"Compiling it with {n} programs at once", 0.35)

    def one(f):                                  # relative paths: the compiler may not take every folder name
        call([CLANG, "-O1", "-std=gnu++20", "-w", "-Iwiikit/runtime", "-c", f"work/cpp/{f}", "-o", f"work/{f[:-4]}.o"])
    with cf.ThreadPoolExecutor(n) as ex:
        todo = [ex.submit(one, f) for f in src]
        try:
            for i, t in enumerate(cf.as_completed(todo), 1):
                t.result()
                progress(f"Compiling the game: {i} of {len(src)}" if PREPARE else f"{i} of {len(src)}", 0.35 + 0.6 * i / len(src))
        except BaseException:
            ex.shutdown(cancel_futures=True)
            raise
    newline()
    step(4, "Putting it together", 0.96)
    with open(os.path.join(WORK, "link.rsp"), "w") as f:
        f.writelines(f"runtime/{o}\n" for o in sorted(os.listdir(os.path.join(DATA, "runtime"))))
        f.writelines(f"work/{s[:-4]}.o\n" for s in src)
    call([CLANG, "-static", "-s", "@work/link.rsp", "-lwinmm", "-Wl,--subsystem,windows", "-o", "work/wiiboot.exe"])
    for a, b in ((os.path.join(WORK, "wiiboot.exe"), "wiiboot.exe"),
                 (os.path.join(WORK, "cpp", "symbols.tsv"), "symbols.tsv")):
        shutil.copyfile(a, os.path.join(GAME, b))
    for f in os.listdir(os.path.join(DATA, "dll")):
        shutil.copyfile(os.path.join(DATA, "dll", f), os.path.join(GAME, f))
    shutil.rmtree(WORK, ignore_errors=True)


def current():
    """The game is built for this version of the package."""
    try:
        with open(os.path.join(GAME, "built.txt")) as a, open(os.path.join(ROOT, "VERSION")) as b:
            return a.read().strip() == b.read().strip() and os.path.exists(os.path.join(GAME, "wiiboot.exe"))
    except OSError:
        return False


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    pause = not PREPARE and "--no-pause" not in sys.argv
    start = time.time()
    try:
        if PREPARE and current():
            print("progress 1 Already built", flush=True)
            return 0
        if not PREPARE:
            print("Super Mario Galaxy 2: building the game from your disc. Only this once.\n")
        os.makedirs(GAME, exist_ok=True)
        marker = os.path.join(GAME, "built.txt")
        if os.path.exists(marker):
            os.remove(marker)
        step(1, "Reading the disc", 0)
        if os.path.isdir(EXTRACT):
            progress("already done")
            newline()
        elif args:
            extract(args[0])
        else:
            raise Stop("No disc image was given.")
        step(2, "Translating the game's code", 0.3)
        build()
        shutil.copyfile(os.path.join(ROOT, "VERSION"), marker)
        print("progress 1 Done" if PREPARE else f"\nDone in {time.time() - start:.0f} s.", flush=True)
        return 0
    except WrongDisc as e:
        print(f"wrong-input game {e}" if PREPARE else f"\n\n{e}")
    except Stop as e:
        print(str(e) if PREPARE else f"\n\n{e}")
    except Exception as e:
        print(f"\n\nSomething went wrong: {type(e).__name__}: {e}")
        with open(os.path.join(ROOT, "setup-error.txt"), "w", encoding="utf-8") as f:
            f.write(f"{type(e).__name__}: {e}\n")
        print("\nThis was saved in setup-error.txt.")
    if pause:
        input("\nPress Enter to close.")
    return 1


if __name__ == "__main__":
    sys.stdout.reconfigure(errors="replace", **({"encoding": "utf-8"} if PREPARE else {}))
    sys.exit(main())
