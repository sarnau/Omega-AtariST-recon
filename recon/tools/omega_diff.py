#!/usr/bin/env python3
"""Show where a reconstructed module first diverges from the original.

    omega_diff.py <file.prg> <module.o> <offset>

omega_verify.py only says found or not found.  When a module does not match,
this lines it up at the offset it should occupy and reports the first word that
differs, ignoring the ones the object's relocation table marks as fixups.
"""
import pathlib, struct, sys


def main(prg, obj, at):
    at = int(at, 0)
    d = pathlib.Path(prg).read_bytes()
    tl, = struct.unpack(">I", d[2:6])
    text = d[28:28 + tl]
    o = pathlib.Path(obj).read_bytes()
    _, otl, odl, obl, osyl = struct.unpack(">HIIII", o[:18])
    ot = o[28:28 + otl]
    rel = o[28 + otl + odl + osyl:]
    bad = 0
    for i in range(0, otl, 2):
        rw = struct.unpack(">H", rel[i:i + 2])[0] & 7 if i + 2 <= len(rel) else 0
        if rw not in (0, 7):
            continue
        a, b = ot[i:i + 2], text[at + i:at + i + 2]
        if a != b:
            if not bad:
                print(f"  first divergence at module offset {i:#06x} "
                      f"= {at + i:#08x} in the program")
            bad += 1
            if bad <= 8:
                print(f"    {at+i:#08x}  ours {a.hex()}  original {b.hex()}")
    print(f"\n  {otl} bytes compared, {bad} differing words"
          if bad else f"\n  {otl} bytes, identical")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
