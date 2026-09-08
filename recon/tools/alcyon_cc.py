#!/usr/bin/env python3
"""Build one module with the native Alcyon toolchain.

    alcyon_cc.py <file.c|file.s> <outdir>

Same contract as hatari_cc.py, but runs the native tools in $ALCYON/bin
instead of the original binaries under emulation.  The two produce
byte-identical objects for this project; `make compare` checks that.

A .c file runs cp68 -> c068 -> c168 -> optimize -> as68.  A .s file is
hand-written assembly and only gets as68, with no optimize pass.

Set ASFLAGS=-n to suppress as68's branch optimisation, and CFLAGS=-s to
reserve the (sp) argument slot only where a call uses it (CFLAGS goes to
c068, CGFLAGS to c168), and OPTFLAGS=-r
to zero a data register with move #0 rather than clr.

IMPORTANT: c068 and c168 must come from the same chain.  The native and
original pairs encode a long constant differently in the .1 intermediate, so
mixing them silently swaps the two halves of every long constant.
"""
import os, pathlib, re, shutil, subprocess, sys, tempfile

ALCYON = pathlib.Path(os.environ["ALCYON"])   # supplied by the Makefile
BIN, INC = ALCYON / "bin", ALCYON / "include"
ASFLAGS = [f for f in os.environ.get("ASFLAGS", "").split() if f]
CFLAGS  = [f for f in os.environ.get("CFLAGS", "").split() if f]   # c068
CGFLAGS = [f for f in os.environ.get("CGFLAGS", "").split() if f]  # c168
OPTFLAGS = [f for f in os.environ.get("OPTFLAGS", "").split() if f]


NOISE = re.compile(r"^\s*(\d+ Total\b|\d+\.\s|$)")


def run(args, work, what):
    r = subprocess.run([str(a) for a in args], cwd=work,
                       capture_output=True, text=True)
    for line in (r.stdout + r.stderr).splitlines():
        if line.strip() and not NOISE.match(line):   # optimize's tally is noise
            print(f"  {line.strip()}")
    if r.returncode != 0:
        sys.exit(f"{what}: exit {r.returncode}")


def main(src, outdir):
    src = pathlib.Path(src).resolve()
    outdir = pathlib.Path(outdir).resolve()
    outdir.mkdir(parents=True, exist_ok=True)
    stem, is_c = src.stem, src.suffix == ".c"

    work = pathlib.Path(tempfile.mkdtemp(prefix="alcyon-"))
    try:
        shutil.copy(src, work / src.name)
        if is_c:
            for h in src.parent.glob("*.h"):
                shutil.copy(h, work / h.name)
            shutil.copy(INC / "PORTAB.H", work / "portab.h")
            run([BIN / "cp68", f"{stem}.c", f"{stem}.i"], work, "cp68")
            run([BIN / "c068", f"{stem}.i", f"{stem}.1", f"{stem}.2", f"{stem}.3",
                 *CFLAGS], work, "c068")
            run([BIN / "c168", f"{stem}.1", f"{stem}.2", f"{stem}.s", *CGFLAGS],
                work, "c168")
            run([BIN / "optimize", *OPTFLAGS, f"{stem}.s"], work, "optimize")
        run([BIN / "as68", "-u", *ASFLAGS, f"{stem}.s"], work, "as68")

        for ext in (("1", "2", "s", "o") if is_c else ("o",)):
            f = work / f"{stem}.{ext}"
            if not f.exists():
                sys.exit(f"{src.name}: pipeline produced no .{ext}")
            shutil.copy(f, outdir / f.name)
        print(f"{src.name} -> {outdir.name}/{stem}.o")
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
