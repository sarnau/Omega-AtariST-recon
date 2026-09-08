#!/usr/bin/env python3
"""Validate the rebuild against the original, per function.

    verify.py <builddir>

Compares each rebuilt function's bytes with the corresponding range of the
original COMMAND.PRG and checks the result against a recorded baseline, so a
change that makes any function worse fails the build.

Differences that are purely unresolved relocations are expected: an object file
has zeroes where the linker will patch addresses in.  Those are counted, not
excused, and the baseline pins how many there may be.
"""
import json, pathlib, re, struct, sys

# name -> (size delta vs target, max differing bytes when sizes match)
# Everything non-zero here is accounted for in MISMATCHES.md.
BASELINE = {
    "_ASM_":     (0, 17),   # relocation only
    "_EndExt":   (0,  2),   # relocation only
    "__main":    (0,  1),   # relocation only
    "_doset":    (0,  0),   # exact
    "_main":     (0, 16),   # structurally exact; add-before-push, plus relocation
    "__initar":  (0,  0),   # its own assembly module
    "_Load":     (2,   0),  # content now matches; +2 is the do/while loop,
                            # which the original writes in 8 bytes, not 10
    "_PTPut":    (0,  2),   # relocation only
    "_puts":     (0,  0),   # exact
    "_putchar":  (0,  0),   # exact
}
C_MODULE_BYTES = 416        # the target region is 416: 414 of code plus 2 bytes
                            # of padding our objects do not emit.  We reach 416
                            # the wrong way -- 416 of code and no padding --
                            # because _Load's loop is 2 bytes long.  Both errors
                            # are real and they cancel; see MISMATCHES.md.
ASM_MODULE_BYTES = 116      # target text 0x00..0x74
LABEL = re.compile(r"L\d+$")


def regions(p):
    d = pathlib.Path(p).read_bytes()
    _, tl, dl, bl, syl = struct.unpack(">HIIII", d[:18])
    o = 28
    return {"header": d[:28], "text": d[o:o + tl], "data": d[o + tl:o + tl + dl],
            "sym": d[o + tl + dl:o + tl + dl + syl],
            "reloc": d[o + tl + dl + syl:]}


def functions(obj):
    o = obj.read_bytes()
    _, tl, dl, bl, syl = struct.unpack(">HIIII", o[:18])
    off = 28 + tl + dl
    fs = []
    for i in range(off, off + syl, 14):
        e = o[i:i + 14]
        n = e[:8].rstrip(b"\x00").decode("latin1")
        t, v = struct.unpack(">H", e[8:10])[0], struct.unpack(">I", e[10:14])[0]
        if (t & 0x0200) and not n.startswith("~") and not LABEL.fullmatch(n):
            fs.append((v, n))
    fs.sort()
    text = o[28:28 + tl]
    return {n: text[v:(fs[i + 1][0] if i + 1 < len(fs) else tl)]
            for i, (v, n) in enumerate(fs)}, tl


def main(build):
    build = pathlib.Path(build)
    tgt = (build / "target/_text.bin").read_bytes()
    man = {f["name"]: f for f in
           json.loads((build / "target/manifest.json").read_text())["functions"]}

    got, cbytes = {}, 0
    for mod in ("cmd1.o", "initar.o", "cmd3.o", "cmd2.o"):
        fs, tl = functions(build / mod)
        got.update(fs); cbytes += tl
    _, abytes = functions(build / "crunts1.o")
    asm = (build / "crunts1.o").read_bytes()
    atl = struct.unpack(">I", asm[2:6])[0]
    asm_text = asm[28:28 + atl]

    rows, bad = [], []

    def check(name, mine, theirs):
        delta = len(mine) - len(theirs)
        ndiff = (0 if delta else
                 sum(1 for a, b in zip(mine, theirs) if a != b))
        exp_d, exp_n = BASELINE[name]
        ok = (delta == exp_d and ndiff <= exp_n)
        status = ("BYTE-IDENTICAL" if delta == 0 and ndiff == 0 else
                  f"size {delta:+d}" if delta else f"{ndiff} byte(s) differ")
        rows.append(f"  {name:<10} {len(theirs):>4} {len(mine):>5}   "
                    f"{status:<16} {'ok' if ok else 'REGRESSED'}")
        if not ok:
            bad.append(f"{name}: got (delta {delta:+d}, {ndiff} diff), "
                       f"baseline (delta {exp_d:+d}, <= {exp_n} diff)")

    check("_ASM_", asm_text, tgt[:ASM_MODULE_BYTES])
    for name in ("_EndExt", "__main", "_doset", "_main", "__initar", "_Load",
                 "_PTPut", "_puts", "_putchar"):
        t = man[name]
        theirs = tgt[t["start"]:t["end"]]
        mine = got.get(name, b"")
        if name == "_putchar":          # target range includes module padding
            theirs = theirs[:len(mine)]
        check(name, mine, theirs)

    print(f"  {'function':<10} {'orig':>4} {'built':>5}   status")
    print("\n".join(rows))
    if abytes != ASM_MODULE_BYTES:
        bad.append(f"assembly module is {abytes} bytes, expected {ASM_MODULE_BYTES}")
    if cbytes != C_MODULE_BYTES:
        bad.append(f"C modules total {cbytes} bytes, expected {C_MODULE_BYTES}")
    exact = sum(1 for r in rows if "BYTE-IDENTICAL" in r)
    print(f"\n  {exact} byte-identical, C modules {cbytes}/{C_MODULE_BYTES} bytes")

    prg = build / "command.prg"
    if prg.exists():
        orig = pathlib.Path(__file__).parent.parent.parent / \
               "Omega Game Code/AUTO/COMMAND.PRG"
        print("\n  whole file, against the original:")
        print(f"    {'region':<8} {'orig':>5} {'built':>6}  differing")
        total = 0
        A, B = regions(orig), regions(prg)
        for k in ("header", "text", "data", "sym", "reloc"):
            o, x = A[k], B[k]
            n = sum(1 for i in range(min(len(o), len(x))) if o[i] != x[i]) \
                + abs(len(o) - len(x))
            total += n
            print(f"    {k:<8} {len(o):>5} {len(x):>6}  {n}")
        size = sum(len(v) for v in A.values())
        print(f"    {'TOTAL':<8} {size:>5} {sum(len(v) for v in B.values()):>6}  "
              f"{total}  ->  {100 * (size - total) // size}% reproduced")
    if bad:
        print("\nREGRESSION:")
        for b in bad:
            print(f"  - {b}")
        return 1
    print("  all functions match their recorded baseline")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1] if len(sys.argv) > 1 else "build"))
