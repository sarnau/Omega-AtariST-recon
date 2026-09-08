#!/usr/bin/env python3
"""Compare two DRI objects section by section.

    cmpobj.py <a.o> <b.o> [label-a] [label-b]

Code differences (text, data, relocations) are failures.  A symbol-table
difference is reported but tolerated: the native c068 does not emit the
"~" local and debug symbols that the original emits by default, so C modules
built the two ways carry different symbol tables while generating identical
code.  Exits non-zero only if code differs.
"""
import struct, sys, pathlib


def sections(p):
    d = pathlib.Path(p).read_bytes()
    _, tl, dl, bl, syl = struct.unpack(">HIIII", d[:18])
    o = 28
    return {"text": d[o:o + tl], "data": d[o + tl:o + tl + dl],
            "sym": d[o + tl + dl:o + tl + dl + syl],
            "reloc": d[o + tl + dl + syl:]}


def main(a, b, la="a", lb="b"):
    A, B = sections(a), sections(b)
    code_ok, sym_ok = True, True
    for k in ("text", "data", "reloc", "sym"):
        same = A[k] == B[k]
        if not same:
            (code_ok, sym_ok) = (code_ok, False) if k == "sym" else (False, sym_ok)
        note = "" if same else f"   {la} {len(A[k])}, {lb} {len(B[k])}"
        print(f"    {k:<6} {'identical' if same else 'DIFFERS'}{note}")
    if not sym_ok and code_ok:
        print("    (symbol tables differ, code does not -- expected: the native "
              "c068 omits the ~ symbols)")
    return 0 if code_ok else 1


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
