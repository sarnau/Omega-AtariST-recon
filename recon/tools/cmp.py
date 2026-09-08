#!/usr/bin/env python3
"""Segment-aware byte comparison of two GEMDOS PRG files."""
import struct, sys


def regions(path):
    d = open(path, 'rb').read()
    magic, tl, dl, bl, syl = struct.unpack('>HIIII', d[:18])
    if magic != 0x601A:
        sys.exit(f'{path}: not a GEMDOS PRG')
    o = 28
    r = [('header', d[:28]), ('text', d[o:o + tl])]
    o += tl
    r.append(('data', d[o:o + dl])); o += dl
    r.append(('symbols', d[o:o + syl])); o += syl
    r.append(('relocs', d[o:]))
    return r, d


def window(b, i, n=16):
    lo = max(0, i - (i % 8))
    return ' '.join(f'{x:02x}' for x in b[lo:lo + n]) or '(empty)'


def main(a, b):
    ra, da = regions(a)
    rb, db = regions(b)
    ok = True
    print(f'{a}  {len(da)} bytes')
    print(f'{b}  {len(db)} bytes\n')
    for (na, va), (nb, vb) in zip(ra, rb):
        if va == vb:
            print(f'  {na:<9} {len(va):#7x}  EQUAL')
            continue
        ok = False
        if len(va) != len(vb):
            print(f'  {na:<9} SIZE DIFFERS: original {len(va):#x}, rebuilt {len(vb):#x}')
        i = next((k for k in range(min(len(va), len(vb))) if va[k] != vb[k]),
                 min(len(va), len(vb)))
        print(f'  {na:<9} DIFFERS at +{i:#x}')
        print(f'    original {window(va, i)}')
        print(f'    rebuilt  {window(vb, i)}')
    print('\nIDENTICAL' if ok else '\nNOT IDENTICAL')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1], sys.argv[2]))
