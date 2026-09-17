#!/usr/bin/env python3
"""Regression corpus: compile the Alcyon library sources and compare each
object with the matching member of the kit's shipped archives.

    corpus.py [--verbose]

The reconstruction of COMMAND.PRG only exercises ten functions, which is a thin
basis for judging changes to the compiler.  The kit ships object archives built
by the original Alcyon, and th-otto's tree carries the corresponding sources, so
every matching pair is a free regression test: compile the source, compare the
text of our object with the shipped one.

No linking is involved, so nothing here depends on module order or relocation.
"""
import os, pathlib, shutil, struct, subprocess, sys, tempfile

ALCYON = pathlib.Path(os.environ.get("ALCYON", pathlib.Path(__file__).parent.parent / "toolchain"))
BIN = ALCYON / "bin"
# The corpus needs two things this repository does not carry: the Alcyon
# kit's shipped archives (ALCYON_KIT) and th-otto's library sources
# (ALCYON_LIBSRC, the folder holding include/ and libsrc/).  Without them the
# corpus is skipped, not failed.
KIT = pathlib.Path(os.environ.get("ALCYON_KIT",
                   "/Users/sarnau/Hatari_C/Compiler/Alcyon/alcyon2"))
SRC = pathlib.Path(os.environ.get("ALCYON_LIBSRC",
                   "/Users/sarnau/Hatari_C/hatari-c/src/orig"))
ARCHIVES = ("LIBF", "GEMLIB")


def text_of(p):
    d = pathlib.Path(p).read_bytes()
    if len(d) < 18 or d[:2] != b"\x60\x1a":
        return None
    _, tl, dl, bl, syl = struct.unpack(">HIIII", d[:18])
    return d[28:28 + tl]


def members(archive, work):
    r = subprocess.run([str(BIN / "ar68"), "t", str(archive)],
                       capture_output=True, text=True)
    return [m.strip() for m in r.stdout.split() if m.strip().endswith(".o")]


def build(src, work):
    """Compile one .c with the Alcyon chain; return the object path or None."""
    stem = src.stem
    shutil.copy(src, work / src.name)
    if not (work / "t").exists():   # see alcyon_cc.py: a short argv[0]
        (work / "t").symlink_to(ALCYON.resolve(), target_is_directory=True)
    tool = pathlib.Path("t") / "bin"
    steps = [
        [tool / "cp68", "-I", str(SRC / "include"), "-I", str(SRC / "libsrc"),
         f"{stem}.c", f"{stem}.i"],   # libsrc holds a private lib.h
        [tool / "c068", f"{stem}.i", f"{stem}.1", f"{stem}.2", f"{stem}.3"],
        [tool / "c168", f"{stem}.1", f"{stem}.2", f"{stem}.s"],
        [tool / "optimize", f"{stem}.s"],
        [tool / "as68", "-u", f"{stem}.s"],
    ]
    for cmd in steps:
        r = subprocess.run([f"./{cmd[0]}"] + [str(c) for c in cmd[1:]],
                           cwd=work,
                           capture_output=True, text=True)
        if r.returncode != 0:
            return None
    o = work / f"{stem}.o"
    return o if o.exists() else None


def main(verbose=False):
    have_kit = any((KIT / arc).exists() for arc in ARCHIVES)
    have_src = (SRC / "libsrc").is_dir()
    if not (have_kit and have_src):
        print("  corpus: SKIPPED -- set ALCYON_KIT and ALCYON_LIBSRC to run it")
        print(f"    kit archives     {'found' if have_kit else 'missing'}: {KIT}")
        print(f"    library sources  {'found' if have_src else 'missing'}: "
              f"{SRC / 'libsrc'}")
        return 0
    work = pathlib.Path(tempfile.mkdtemp(prefix="corpus-"))
    ref = work / "ref"; ref.mkdir()
    mine = work / "mine"; mine.mkdir()
    exact = size_ok = differ = failed = 0
    rows = []
    try:
        for arc in ARCHIVES:
            a = KIT / arc
            if not a.exists():
                continue
            shutil.copy(a, ref / arc)
            for m in members(ref / arc, ref):
                csrc = SRC / "libsrc" / (m[:-2] + ".c")
                if not csrc.exists():
                    continue
                subprocess.run([str(BIN / "ar68"), "x", arc, m],
                               cwd=ref, capture_output=True)
                theirs = text_of(ref / m)
                obj = build(csrc, mine)
                ours = text_of(obj) if obj else None
                if theirs is None or ours is None:
                    failed += 1; rows.append((m, "did not build")); continue
                if len(ours) != len(theirs):
                    differ += 1
                    rows.append((m, f"size {len(ours) - len(theirs):+d} "
                                    f"(shipped {len(theirs)})"))
                else:
                    n = sum(1 for x, y in zip(ours, theirs) if x != y)
                    if n == 0:
                        exact += 1; rows.append((m, f"BYTE-IDENTICAL ({len(ours)})"))
                    else:
                        size_ok += 1
                        rows.append((m, f"{n}/{len(ours)} bytes differ"))
    finally:
        shutil.rmtree(work, ignore_errors=True)

    total = exact + size_ok + differ + failed
    if verbose:
        for m, s in sorted(rows):
            print(f"    {m:<14} {s}")
    print(f"  corpus: {total} library objects compared")
    print(f"    byte-identical      {exact}")
    print(f"    right size          {size_ok}")
    print(f"    size differs        {differ}")
    print(f"    did not build       {failed}")
    return 0


if __name__ == "__main__":
    sys.exit(main("--verbose" in sys.argv))
