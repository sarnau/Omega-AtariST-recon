"""Write one agent brief per target range.

    python3 tools/brief.py OUTDIR NOTES.md 0x18392:0x185b4 0x185b4:0x18986 ...

Each brief is tools/brief_template.md with the range filled in, the region
notes from NOTES.md pasted in, and a facts block extracted from the binary:
the opcodes in the range (tools/opcodes.py), every longword in text+data that
points at the range start, and every call target and data/bss operand in the
range, each looked up against the committed sources and the built objects.
The c168 named-flag list is read from main.c at generation time, so it cannot
go stale the way a hand-kept copy did twice.

Run `make omega` first: the name lookup reads build/ranges.txt and build/*.o.

This lives in the repository on purpose.  Its first version was in /tmp and a
reboot deleted it along with every brief it had written.
"""
import pathlib, re, struct, subprocess, sys, tempfile

R = pathlib.Path(__file__).resolve().parents[1]
PRG = R.parent / "Omega Game Code" / "OMEGA.PRG"
EXTA = re.compile(r'^EXTERN\s+(.+?)\s*\**\s*(\w+)\s*(?:\(\s*\)|\[[^\]]*\](?:\[[^\]]*\])?)?\s*;(.*)$', re.M)


def load():
    d = PRG.read_bytes()
    tl, dl = struct.unpack(">II", d[2:10])
    return d[28:28 + tl], d[28:28 + tl + dl]


def names_from_sources():
    a2n = {}
    for p in sorted((R / "omega").glob("*.c")) + sorted((R / "omega").glob("*.h")):
        for m in EXTA.finditer(p.read_text()):
            h = re.search(r"0x([0-9a-f]+)", m.group(3))
            if h:
                a2n.setdefault(int(h.group(1), 16), set()).add((m.group(2), p.name))
    return a2n


def modules_and_symbols():
    rng, sym = {}, {}
    for line in (R / "build" / "ranges.txt").read_text().splitlines():
        f = line.split()
        if len(f) == 3 and f[2].startswith("0x"):
            rng[f[0]] = (int(f[2], 16), int(f[1]))
    for name, (base, _) in rng.items():
        o = R / "build" / f"{name}.o"
        if not o.exists():
            continue
        d = o.read_bytes()
        _, tl, dl, bl, syl = struct.unpack(">HIIII", d[:18])
        st = d[28 + tl + dl:28 + tl + dl + syl]
        for i in range(0, len(st) - 13, 14):
            nm = st[i:i + 8].split(b"\0")[0].decode("latin1")
            flags, val = struct.unpack(">HI", st[i + 8:i + 14])
            # defined (0x8000), text (0x0200), not an external reference (0x0800)
            if nm.startswith("_") and flags & 0x8000 and flags & 0x0200 and not flags & 0x0800:
                sym.setdefault(base + val, (nm[1:], name))
    return rng, sym


def lookup(a, a2n, rng, sym):
    if a in a2n:
        ns = sorted({n for n, _ in a2n[a]})
        files = sorted({f for _, f in a2n[a]})
        tag = " / ".join(ns)
        if len(ns) > 1:
            tag += "  (SEVERAL NAMES -- check which one this use means)"
        return f"{tag}  [FILE] {', '.join(files[:3])}"
    if a in sym:
        return f"{sym[a][0]}  [FILE] defined in {sym[a][1]}.c (object symbol table)"
    for name, (b, s) in rng.items():
        if b <= a < b + s:
            return f"(inside committed {name}, {b:#07x}+{s})"
    return "UNNAMED"


def disasm(text, lo, hi):
    with tempfile.NamedTemporaryFile(suffix=".bin", delete=False) as f:
        f.write(text[lo:hi])
    return subprocess.run(["m68k-elf-objdump", "-D", "-b", "binary", "-m", "m68k:68000",
                           f"--adjust-vma={lo}", f.name], capture_output=True, text=True).stdout


def facts(lo, hi, text, image, opc, a2n, rng, sym):
    s = disasm(text, lo, hi)
    calls = sorted({int(m, 16) for m in re.findall(r"jsr 0x([0-9a-f]+)", s)})
    globs = sorted({int(m, 16) for m in re.findall(r"0x(3[0-9a-f]{4})\b", s)} - set(calls))
    refs = [i for i in range(0, len(image) - 3, 2) if struct.unpack(">I", image[i:i + 4])[0] == lo]
    out = [f"## 0x{lo:05x}..0x{hi:05x}  ({hi - lo} bytes)"]
    ops = [(a, opc[a]) for a in sorted(opc) if lo <= a < hi]
    if ops:
        out.append("   THE OPCODES IN THIS RANGE, from tools/opcodes.py (NEW_SYN.DAT + cmdtab):")
        out += [f"     {a:#07x}  optab slot {n:>3}  {t}" for a, (n, t) in ops]
    out.append(f"   longwords pointing at 0x{lo:05x} in text+data ({len(refs)}): "
               + (", ".join(f"{r:#07x} {lookup(r, a2n, rng, sym)}" for r in refs) or "none"))
    out.append("   calls:")
    out += [f"     {c:#07x}  {lookup(c, a2n, rng, sym)}" for c in calls]
    out.append("   absolute operands in the data/bss range:")
    out += [f"     {g:#07x}  {lookup(g, a2n, rng, sym)}" for g in globs]
    return "\n".join(out)


def main(argv):
    if len(argv) < 3:
        sys.exit(__doc__)
    outdir, notes = pathlib.Path(argv[0]), pathlib.Path(argv[1]).read_text()
    outdir.mkdir(parents=True, exist_ok=True)
    text, image = load()
    a2n = names_from_sources()
    rng, sym = modules_and_symbols()
    opc = {}
    for l in subprocess.run(["python3", str(R / "tools" / "opcodes.py")],
                            capture_output=True, text=True, cwd=R).stdout.splitlines():
        f = l.split(None, 2)
        if len(f) == 3 and f[1].startswith("01"):
            opc[int(f[1], 16)] = (f[0], f[2])
    flags = sorted(set(re.findall(r'\{\s*"([a-z0-9]+)"\s*,\s*&\w+flag\s*\}',
                                  (R / "toolchain/src/cgen/main.c").read_text())))
    tpl = (R / "tools" / "brief_template.md").read_text()
    for n, spec in enumerate(argv[2:], 1):
        lo, hi = (int(x, 16) for x in spec.split(":"))
        b = (tpl.replace("@@RANGE@@", f"0x{lo:05x}..0x{hi:05x} ({hi - lo} bytes)")
                .replace("@@LO@@", hex(lo)).replace("@@HI@@", hex(hi))
                .replace("@@NOTES@@", notes.strip())
                .replace("@@FLAGS@@", " ".join("-@" + x for x in flags))
                .replace("@@NFLAGS@@", str(len(flags)))
                .replace("@@NMODS@@", str(len(rng)))
                .replace("@@EXTRACT@@", facts(lo, hi, text, image, opc, a2n, rng, sym)))
        p = outdir / f"brief_{n}_{lo:05x}.md"
        p.write_text(b)
        print(p)


if __name__ == "__main__":
    main(sys.argv[1:])
