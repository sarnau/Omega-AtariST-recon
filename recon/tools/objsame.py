#!/usr/bin/env python3
"""Do two Alcyon objects carry the same code?

    objsame.py OLD_DIR NEW_DIR

Compares every object present in both directories by what reaches the linked
program: the text and data bytes, the bss size, every relocation's kind, and
for an external reference the symbol it names.  Symbol-table order, and
external references nothing relocates, are ignored -- a header that declares
more names than a module uses changes both without changing the program.
"""
import pathlib, struct, sys


def parse(p):
    d = p.read_bytes()
    _, tl, dl, bl, sl = struct.unpack(">HIIII", d[:18])
    st = d[28 + tl + dl:28 + tl + dl + sl]
    names = [st[i:i + 8].split(b"\0")[0] for i in range(0, len(st), 14)]
    defs = {}
    for i in range(0, len(st), 14):
        f, v = struct.unpack(">HI", st[i + 8:i + 14])
        if f & 0x2000 and not f & 0x0800:
            defs[names[i // 14]] = (f & 0x0700, v)
    rel = d[28 + tl + dl + sl:]
    words = [struct.unpack(">H", rel[i:i + 2])[0] for i in range(0, len(rel) - 1, 2)]
    rk = []
    for w in words:
        k = w & 7
        rk.append((k, names[w >> 3] if k in (4, 6) and (w >> 3) < len(names) else None))
    return d[28:28 + tl + dl], bl, rk, defs


def main(a, b):
    a, b = pathlib.Path(a), pathlib.Path(b)
    n = bad = 0
    for p in sorted(a.glob("*.o")):
        q = b / p.name
        if not q.exists():
            continue
        n += 1
        if parse(p) != parse(q):
            bad += 1
            print("  differs:", p.name)
    print(f"  {n} objects compared, {bad} differ in code, data, relocations or definitions")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:3]))
