#!/usr/bin/env python3
"""Check a GEMDOS program for the compiler-revision signatures we identified.

    markers.py <file.prg> [<file.prg> ...]

Each of the nine flags the reconstruction passes was justified by a measurable
difference between the kit's compiler and the one Origin used.  Those show up as
instruction counts, so a second binary can be tested for the same revision
without reconstructing a line of it.
"""
import pathlib, struct, sys


def text_of(p):
    d = pathlib.Path(p).read_bytes()
    tl, dl, bl, syl = struct.unpack(">IIII", d[2:18])
    return d[28:28 + tl], tl


def words(t):
    return [struct.unpack(">H", t[i:i + 2])[0] for i in range(0, len(t) - 1, 2)]


def main(*paths):
    for p in paths:
        t, tl = text_of(p)
        w = words(t)
        n = len(w)
        nop = sum(1 for x in w if x == 0x4E71)
        movb = sum(1 for x in w if (x & 0xF1FF) == 0x103C)          # move.b #imm,Dn
        clrd = sum(1 for x in w if (x & 0xFF38) == 0x4200 and (x & 0x38) == 0
                   and (x & 0xC0) != 0xC0)                          # clr.x Dn
        movi0 = sum(1 for i, x in enumerate(w)
                    if (x & 0xF1FF) == 0x303C and i + 1 < n and w[i + 1] == 0)
        lea6 = sum(1 for x in w if (x & 0xF1FF) == 0x41EE)          # lea d(a6),An
        mova6 = sum(1 for x in w if (x & 0xF1FF) == 0x200E)         # move.l a6,Dn
        stkop = sum(1 for x in w if (x & 0xFF3F) == 0x0017
                    and (x & 0x0F00) in (0, 0x200, 0x400, 0x600, 0xA00, 0xC00))
        links = [struct.unpack(">h", t[2 * i + 2:2 * i + 4])[0]
                 for i, x in enumerate(w) if x == 0x4E56 and i + 1 < n]
        slot = sum(1 for d in links if d == -4)
        print(f"  {pathlib.Path(p).name}   text {tl}, 4-aligned {tl % 4 == 0}")
        print(f"    link a6 frames            {len(links)}   of which #-4  {slot}")
        print(f"    nop                       {nop}      (as68 -k)")
        print(f"    move.b #imm,Dn            {movb}      (c168 -b)")
        print(f"    clr.x Dn  /  move #0,Dn   {clrd} / {movi0}   (optimize -r)")
        print(f"    lea d(a6),An / move.l a6,Dn  {lea6} / {mova6}   (c168 -p)")
        print(f"    arithmetic to (sp)        {stkop}      (c168 -r)")
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
