#!/usr/bin/env python3
"""Build one module with the authentic Alcyon toolchain under Hatari.

    hatari_cc.py <file.c|file.s> <outdir>

A .c file runs the full pipeline: cp68 -> c068 -> c168 (all emulated, because
the natively built c168 word-swaps long constants) -> optimize (native) ->
as68 (emulated).  A .s file is hand-written assembly and only gets as68 -- no
optimize pass.

Set ASFLAGS=-n to suppress as68's branch optimisation.  CFLAGS is not
honoured here: the emulated c068/c168 are the kit's own binaries and have
no -s.  OPTFLAGS reaches the native optimize pass, which is ours.  Outputs land in
<outdir>; the source directory keeps only sources.

Reads $ALCYON for the toolchain folder and $HATARI_MCP for the emulator
harness; the Makefile supplies both.
"""
import os, pathlib, shutil, subprocess, sys, tempfile

ALCYON = pathlib.Path(os.environ["ALCYON"])
ORIG, INC = ALCYON / "orig", ALCYON / "include"
OPT = ALCYON / "bin" / "optimize"        # the kit ships no optimize pass
MCP = os.environ["HATARI_MCP"]
ASFLAGS = os.environ.get("ASFLAGS", "")
OPTFLAGS = [f for f in os.environ.get("OPTFLAGS", "").split() if f]


def run(server, work, prog, args, what):
    reply = server.run_program(str(work / prog), args=args, wait=True, timeout_s=180)
    if "it terminated" not in reply:
        sys.exit(f"{what}: did not terminate cleanly\n{reply}")
    for line in reply.splitlines():
        s = line.strip()
        if s and not s.startswith(("cold booted", "console output", "It wrote nothing")):
            print(f"  {s}")


def main(src, outdir):
    src = pathlib.Path(src).resolve()
    outdir = pathlib.Path(outdir).resolve()
    outdir.mkdir(parents=True, exist_ok=True)
    base = src.stem.upper()[:8]
    is_c = src.suffix == ".c"

    sys.path.insert(0, MCP)
    from hatari_mcp import server

    work = pathlib.Path(tempfile.mkdtemp(prefix="alcyon-"))
    try:
        shutil.copy(ORIG / "AS68.PRG", work / "AS68.TTP")
        for extra in ("AS68INIT", "AS68SYMB.DAT", "PORTAB.H"):
            shutil.copy(INC / extra, work / extra)
        if is_c:
            shutil.copy(ORIG / "CP68.PRG", work / "CP68.TTP")
            shutil.copy(ORIG / "C068.PRG", work / "C068.TTP")
            shutil.copy(ORIG / "C168.PRG", work / "C168.TTP")
            for h in src.parent.glob("*.h"):
                shutil.copy(h, work / h.name.upper())
        shutil.copy(src, work / f"{base}{src.suffix.upper()}")

        server.start()
        if is_c:
            run(server, work, "CP68.TTP", rf"C:\{base}.C C:\{base}.I", "cp68")
            run(server, work, "C068.TTP",
                rf"C:\{base}.I C:\{base}.1 C:\{base}.2 C:\{base}.3", "c068")
            run(server, work, "C168.TTP", rf"C:\{base}.1 C:\{base}.2 C:\{base}.S", "c168")
            subprocess.run([str(OPT), *OPTFLAGS, f"{base}.S"], cwd=work,
                           capture_output=True, check=True)
        run(server, work, "AS68.TTP",
            rf"-l -u {ASFLAGS} C:\{base}.S".replace("  ", " "), "as68")

        produced = ["1", "2", "S", "O"] if is_c else ["O"]
        for ext in produced:
            f = work / f"{base}.{ext}"
            if not f.exists():
                sys.exit(f"{src.name}: pipeline produced no .{ext}")
            shutil.copy(f, outdir / f"{src.stem}.{ext.lower()}")
        print(f"{src.name} -> {outdir.name}/{src.stem}.o")
    finally:
        try:
            server.quit()
        except Exception:
            pass
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
