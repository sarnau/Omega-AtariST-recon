#!/usr/bin/env python3
"""Dump a GEMDOS PRG's DRI symbol table.

    symdump.py <file.prg> [<other.prg>]

With two files it lines the two tables up side by side, which is how the
reconstruction's remaining difference is read.
"""
import pathlib, struct, sys

FLAGS = [(0x8000, "defined"), (0x4000, "equated"), (0x2000, "global"),
         (0x1000, "equated reg"), (0x0800, "external ref"), (0x0400, "data"),
         (0x0200, "text"), (0x0100, "bss")]


def syms(p):
    d = pathlib.Path(p).read_bytes()
    tl, dl, bl, syl = struct.unpack(">IIII", d[2:18])
    o = 28 + tl + dl
    out = []
    for i in range(o, o + syl, 14):
        name = d[i:i + 8].rstrip(b"\0").decode("latin-1")
        fl, val = struct.unpack(">HI", d[i + 8:i + 14])
        out.append((name, fl, val))
    return out


def show(s):
    return [f"{n:<9} {f:#06x} {v:#08x} {' '.join(t for m, t in FLAGS if f & m)}"
            for n, f, v in s]


def main(a, b=None):
    A = syms(a)
    if b is None:
        for line in show(A):
            print("  " + line)
        print(f"  {len(A)} symbols, {len(A) * 14} bytes")
        return 0
    B = syms(b)
    la, lb = show(A), show(B)
    print(f"  {'ORIGINAL':<44}  OURS")
    for i in range(max(len(la), len(lb))):
        x = la[i] if i < len(la) else ""
        y = lb[i] if i < len(lb) else ""
        mark = "  " if x == y else "!!"
        print(f"{mark}{x:<44}  {y}")
    print(f"\n  {len(A)} symbols ({len(A) * 14} bytes) vs "
          f"{len(B)} ({len(B) * 14} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
