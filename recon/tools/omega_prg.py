#!/usr/bin/env python3
"""Link OMEGA.PRG from every module and compare it with the original.

    omega_prg.py [--build DIR] [--out FILE]

The modules are linked in text order (build/ranges.txt), with commons.o last,
by link68 without a symbol table -- the original carries none -- and with
program flags 0, as its header has them (link68's default is 7), and made
into a GEMDOS program by relmod.  While symbols are still undefined the link
uses [UNDEFINED] and says how many; the program cannot be identical until
that count is zero.

The comparison is by region: the header, text, data and the relocation table
that follows them.  For each region it prints the number of differing bytes
and the first few differences, so progress can be measured long before the
file matches.  Exits 0 only when the whole file is identical.
"""
import pathlib, shutil, struct, subprocess, sys, tempfile

R = pathlib.Path(__file__).resolve().parents[1]
PRG = R.parent / "Omega Game Code" / "OMEGA.PRG"
BIN = R / "toolchain" / "bin"


def link(build, work):
    rows = [l.split() for l in open(build / "ranges.txt") if l.strip()]
    objs = [r[0] + ".o" for r in sorted(rows, key=lambda r: int(r[2], 16))]
    if (build / "commons.o").exists():
        objs.append("commons.o")
    for o in objs:
        shutil.copy(build / o, work / o)
    lines, cur = [], "omega.68k ="
    for o in objs:
        sep = " " if cur.endswith("=") else ","
        if len(cur) + len(o) > 200:
            lines.append(cur + ",")
            cur, sep = "", ""
        cur += sep + o
    lines.append(cur)
    (work / "cmd.lnk").write_text("\n".join(lines) + "\n")
    # a first pass counts the undefined symbols link68 reports
    r = subprocess.run([str(BIN / "link68"), "[PRGFLAGS[0],COMMAND[cmd.lnk]]"],
                       cwd=work, capture_output=True, text=True)
    undef = [l.strip() for l in (r.stdout + r.stderr).splitlines()
             if l.strip().startswith("_") or l.strip().startswith("Lg")]
    if r.returncode or not (work / "omega.68k").exists():
        r = subprocess.run([str(BIN / "link68"), "[PRGFLAGS[0],UNDEFINED,COMMAND[cmd.lnk]]"],
                           cwd=work, capture_output=True, text=True)
        if r.returncode or not (work / "omega.68k").exists():
            sys.exit("link68 failed:\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([str(BIN / "relmod"), "omega.68k", "omega.prg"],
                       cwd=work, capture_output=True, text=True)
    if r.returncode or not (work / "omega.prg").exists():
        sys.exit("relmod failed:\n" + r.stdout[-2000:] + r.stderr[-2000:])
    return (work / "omega.prg").read_bytes(), sorted(set(undef))


def regions(d):
    tl, dl = struct.unpack(">II", d[2:10])
    return [("header", 0, 28), ("text", 28, 28 + tl),
            ("data", 28 + tl, 28 + tl + dl), ("relocations", 28 + tl + dl, len(d))]


def main(argv):
    build = R / "build"
    if "--build" in argv:
        build = pathlib.Path(argv[argv.index("--build") + 1])
    want = PRG.read_bytes()
    work = pathlib.Path(tempfile.mkdtemp(prefix="omprg-"))
    try:
        got, undef = link(build, work)
    finally:
        pass
    if "--out" in argv:
        pathlib.Path(argv[argv.index("--out") + 1]).write_bytes(got)
    shutil.rmtree(work)

    print(f"  undefined symbols: {len(undef)}"
          + (f" ({', '.join(undef[:12])}{' ...' if len(undef) > 12 else ''})" if undef else ""))
    print(f"  size: linked {len(got)}, original {len(want)}")
    same = got == want
    for (name, lo, hi), (_, glo, ghi) in zip(regions(want), regions(got)):
        a, b = want[lo:hi], got[glo:ghi]
        n = sum(1 for x, y in zip(a, b) if x != y) + abs(len(a) - len(b))
        first = [i for i in range(min(len(a), len(b))) if a[i] != b[i]][:4]
        where = ", ".join(f"+{i:#x}" for i in first)
        print(f"  {name:<12} {len(b):7d} of {len(a):7d} bytes, {n} differ"
              + (f" (first at {where})" if n else ""))
    print("  OMEGA.PRG IS BYTE-IDENTICAL" if same else "  not identical yet")
    return 0 if same else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
