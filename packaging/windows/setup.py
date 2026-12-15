"""Builds the game from the player's own disc, inside the extracted package.

    data/python/python.exe data/setup.py [DISC] [--no-pause]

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


def progress(text):
    print("\r    " + text.ljust(60), end="", flush=True)


def extract(path):
    from wiikit import aes, disc
    aes._AES = WindowsAES.open()
    if not os.path.isfile(path):
        raise Stop(f"There is no file {path}")
    try:
        h = disc.header(disc.open_disc(path))
    except (Exception, SystemExit) as e:
        raise Stop(f"This file is not a Wii disc image that can be read ({e}).")
    if h["game_id"] != "SB4E01":
        raise Stop(f"This is '{h['title']}' ({h['game_id']}). Only the American disc of "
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
            progress(f"{n} files")
    disc.extract(path, new, log=log)
    progress(f"{n - 1} files\n")
    with open(os.path.join(new, "sys", "main.dol"), "rb") as f:
        if hashlib.sha1(f.read()).hexdigest() != DOL_SHA1:
            shutil.rmtree(new)
            raise Stop("This disc's program is not the known one: the image is modified or damaged.")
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
    print(f"[3/4] Compiling it with {n} programs at once")

    def one(f):                                  # relative paths: the compiler may not take every folder name
        call([CLANG, "-O1", "-std=gnu++20", "-w", "-Iwiikit/runtime", "-c", f"work/cpp/{f}", "-o", f"work/{f[:-4]}.o"])
    with cf.ThreadPoolExecutor(n) as ex:
        todo = [ex.submit(one, f) for f in src]
        try:
            for i, t in enumerate(cf.as_completed(todo), 1):
                t.result()
                progress(f"{i} of {len(src)}")
        except BaseException:
            ex.shutdown(cancel_futures=True)
            raise
    print()
    print("[4/4] Putting it together")
    with open(os.path.join(WORK, "link.rsp"), "w") as f:
        f.writelines(f"runtime/{o}\n" for o in sorted(os.listdir(os.path.join(DATA, "runtime"))))
        f.writelines(f"work/{s[:-4]}.o\n" for s in src)
    call([CLANG, "-static", "-s", "@work/link.rsp", "-lwinmm", "-o", "work/wiiboot.exe"])
    for a, b in ((os.path.join(WORK, "wiiboot.exe"), "wiiboot.exe"),
                 (os.path.join(WORK, "cpp", "symbols.tsv"), "symbols.tsv")):
        shutil.copyfile(a, os.path.join(GAME, b))
    for f in os.listdir(os.path.join(DATA, "dll")):
        shutil.copyfile(os.path.join(DATA, "dll", f), os.path.join(GAME, f))
    shutil.rmtree(WORK, ignore_errors=True)


def main():
    args = [a for a in sys.argv[1:] if a != "--no-pause"]
    pause = "--no-pause" not in sys.argv
    start = time.time()
    try:
        print("Super Mario Galaxy 2: building the game from your disc. Only this once.\n")
        os.makedirs(GAME, exist_ok=True)
        marker = os.path.join(GAME, "built.txt")
        if os.path.exists(marker):
            os.remove(marker)
        print("[1/4] Reading the disc")
        if os.path.isdir(EXTRACT):
            print("    already done")
        elif args:
            extract(args[0])
        else:
            raise Stop("No disc image was given.")
        print("[2/4] Translating the game's code")
        build()
        shutil.copyfile(os.path.join(ROOT, "VERSION"), marker)
        print(f"\nDone in {time.time() - start:.0f} s.")
        return 0
    except Stop as e:
        print(f"\n\n{e}")
    except Exception as e:
        print(f"\n\nSomething went wrong: {type(e).__name__}: {e}")
        with open(os.path.join(ROOT, "setup-error.txt"), "w", encoding="utf-8") as f:
            f.write(f"{type(e).__name__}: {e}\n")
        print("\nThis was saved in setup-error.txt.")
    if pause:
        input("\nPress Enter to close.")
    return 1


if __name__ == "__main__":
    sys.stdout.reconfigure(errors="replace")
    sys.exit(main())
