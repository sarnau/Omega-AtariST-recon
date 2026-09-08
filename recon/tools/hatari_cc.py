#!/usr/bin/env python3
"""Run the authentic Alcyon front end (cp68 + c068) under Hatari.

The natively-built c068 is a different revision from the one Origin used: it
reserves 4 bytes in every function's `link` and names local symbols differently.
The original C068.PRG is faithful -- verified byte-exact against the reference
ATOD.1/ATOD.2 intermediates -- so the front end runs emulated and the rest of
the pipeline (c168, optimize, as68) runs natively, c168 having been proven
identical given the same intermediates.

usage: hatari_cc.py <file.c> [outdir]
produces <base>.1 and <base>.2 next to the source (or in outdir).
"""
import os, pathlib, shutil, subprocess, sys, tempfile

KIT = pathlib.Path("/Users/sarnau/Hatari_C/comparison/ALCYON")
MCP = "/Users/sarnau/Downloads/Hatari/hatari-mcp"
DK = pathlib.Path("/Users/sarnau/Hatari_C/Compiler/ATARI_DK/DISK_1/COMPILER")
ASFLAGS = os.environ.get("ASFLAGS", "")   # e.g. "-n" to suppress branch optimisation
OPT = pathlib.Path("/Users/sarnau/Hatari_C/hatari-c/bin/optimize")


def main(src, outdir=None):
    src = pathlib.Path(src).resolve()
    outdir = pathlib.Path(outdir).resolve() if outdir else src.parent
    base = src.stem.upper()[:8]

    sys.path.insert(0, MCP)
    from hatari_mcp import server

    work = pathlib.Path(tempfile.mkdtemp(prefix="alcyon-"))
    try:
        shutil.copy(KIT / "CP68.PRG", work / "CP68.TTP")
        shutil.copy(KIT / "C068.PRG", work / "C068.TTP")
        shutil.copy(KIT / "C168.PRG", work / "C168.TTP")
        shutil.copy(DK / "AS68.PRG", work / "AS68.TTP")
        shutil.copy(DK / "PORTAB.H", work / "PORTAB.H")
        for extra in ("AS68INIT", "AS68SYMB.DAT"):
            shutil.copy(DK / extra, work / extra)
        shutil.copy(src, work / f"{base}.C")
        for h in src.parent.glob("*.h"):          # headers cp68 will #include
            shutil.copy(h, work / h.name.upper())

        server.start()
        for prog, args in (
            ("CP68.TTP", rf"C:\{base}.C C:\{base}.I"),
            ("C068.TTP", rf"C:\{base}.I C:\{base}.1 C:\{base}.2 C:\{base}.3"),
            ("C168.TTP", rf"C:\{base}.1 C:\{base}.2 C:\{base}.S"),
        ):
            reply = server.run_program(str(work / prog), args=args,
                                       wait=True, timeout_s=120)
            if "it terminated" not in reply:
                print(reply, file=sys.stderr)
                sys.exit(f"{prog} did not terminate cleanly")
            for line in reply.splitlines():
                s = line.strip()
                if s and not s.startswith(("cold booted", "console output")):
                    print(f"  {s}")

        subprocess.run([str(OPT), f"{base}.S"], cwd=work,
                       capture_output=True, check=True)
        reply = server.run_program(str(work / "AS68.TTP"),
                                   args=rf"-l -u {ASFLAGS} C:\{base}.S".replace("  ", " "),
                                   wait=True, timeout_s=150)
        if "it terminated" not in reply:
            print(reply, file=sys.stderr); sys.exit("as68 did not terminate cleanly")

        for ext in ("1", "2", "S", "O"):
            produced = work / f"{base}.{ext}"
            if not produced.exists():
                sys.exit(f"pipeline produced no .{ext}")
            shutil.copy(produced, outdir / f"{src.stem}.{ext.lower()}")
        print(f"{src.name}: .1 / .2 / .s / .o written to {outdir}")
    finally:
        try:
            server.quit()
        except Exception:
            pass
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main(*sys.argv[1:])
