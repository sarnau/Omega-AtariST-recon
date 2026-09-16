#!/usr/bin/env python3
"""Write the bss definitions for one run of OMEGA.PRG's per-file bss.

    bssgen.py LO HI

OMEGA.PRG's bss starts with each source file's own uninitialised variables,
file by file in link order (0x36488..0x38eb2); the commons follow.  A module
compiled with c068 -G lays out its uninitialised globals in its own bss, in
definition order, so a run of the image's bss is reproduced by defining its
variables, in address order, in the first module of the run.

This prints those definitions for the addresses LO..HI.  Each variable's type
comes from the tree's EXTERN declarations for its address; its size is the
distance to the next known address.  Bytes a declaration does not explain are
reserved by a static pad array named after its address -- a variable no C
module names (a static of the original, or one only the assembly reaches).
"""
import pathlib, re, sys

R = pathlib.Path(__file__).resolve().parents[1]
EXT = re.compile(r'^EXTERN\s+(?P<type>[^;]*?)\s*(?P<star>\**)\s*(?P<name>\w+)'
                 r'\s*(?P<dims>(?:\[[^\]]*\])*)\s*;\s*/\*\s*0x(?P<addr>[0-9a-f]+)', re.M)
SIZE = {"BYTE": 1, "UBYTE": 1, "BOOLEAN": 1, "WORD": 2, "UWORD": 2,
        "LONG": 4, "ULONG": 4}


def decls():
    out = {}
    for p in sorted((R / "omega").glob("*.c")):
        for m in EXT.finditer(p.read_text()):
            if "(" in p.read_text()[m.start():m.end()].split("/*")[0]:
                continue                        # a function
            a = int(m.group("addr"), 16)
            out.setdefault(a, []).append((m.group("name"), m.group("type"),
                                          m.group("star"), m.group("dims")))
    return out


def elem(t, star):
    if star:
        return 4
    return SIZE.get(t.split()[-1] if t else "", None)


def main(lo, hi):
    d = decls()
    addrs = sorted(a for a in d if lo <= a < hi)
    pos = lo
    for i, a in enumerate(addrs):
        if a > pos:
            print(f"static BYTE bss{pos:05x}[{a - pos}];\t/* no C name */")
        nxt = addrs[i + 1] if i + 1 < len(addrs) else hi
        span = nxt - a
        name, t, star, dims = sorted(d[a], key=lambda x: -len(x[3]))[0]
        es = elem(t, star)
        if es is None:
            print(f"/* {a:#x} {name}: {t} -- size unknown, {span} bytes */")
            pos = nxt
            continue
        if dims:
            inner = re.findall(r"\[(\d*)\]", dims)
            sub = 1
            for k in inner[1:]:
                sub *= int(k)
            n = span // (es * sub)
            decl = f"{t} {star}{name}[{n}]" + "".join(f"[{k}]" for k in inner[1:])
            used = n * es * sub
        else:
            decl = f"{t} {star}{name}"
            used = es
        used = (used + 1) & ~1
        print(f"{decl};\t\t\t/* {a:#07x} */")
        pos = a + used
        if pos < nxt:
            print(f"static BYTE bss{pos:05x}[{nxt - pos}];\t/* no C name */")
            pos = nxt


if __name__ == "__main__":
    main(int(sys.argv[1], 0), int(sys.argv[2], 0))
