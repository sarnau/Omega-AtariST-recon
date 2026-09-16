#!/usr/bin/env python3
"""Place every module's .data in OMEGA.PRG's data segment, in link order.

    omega_data.py [--gaps] [--build DIR]

link68 concatenates the modules' data segments in the order it concatenates
their text, so once the text is placed (build/ranges.txt) the data has to
follow the same order.  Each module's data is searched for from the end of
the previous module's data onward, with the words its own relocation table
marks masked, exactly as omega_verify.py does for text.

The report lists every module with data, where it lands, and every gap: a run
of image data that no module's .data accounts for.  A gap lies between two
modules in link order, so it belongs to one of the modules between them --
data they declare EXTERN today but must define for the link to come out
byte-identical.  A module whose data cannot be found in order is reported as
MISPLACED.
"""
import pathlib, struct, sys

R = pathlib.Path(__file__).resolve().parents[1]
PRG = R.parent / "Omega Game Code" / "OMEGA.PRG"


def image():
    d = PRG.read_bytes()
    tl, dl, bl = struct.unpack(">III", d[2:14])
    return d[28 + tl:28 + tl + dl], tl, dl, bl


def obj_data(p):
    d = p.read_bytes()
    _, tl, dl, bl, sl = struct.unpack(">HIIII", d[:18])
    data = d[28 + tl:28 + tl + dl]
    rel = d[28 + tl + dl + sl:]
    drel = rel[tl:tl + dl]
    mask = [struct.unpack(">H", drel[i:i + 2])[0] & 7 not in (0, 7)
            if i + 2 <= len(drel) else False for i in range(0, dl, 2)]
    return data, mask, bl


def find(img, data, mask, start):
    n = len(data)
    for base in range(start, len(img) - n + 1, 2):
        ok = True
        for k in range(0, n, 2):
            if not mask[k // 2] and img[base + k:base + k + 2] != data[k:k + 2]:
                ok = False
                break
        if ok:
            return base
    return None


def place(build):
    img, tl, dl, bl = image()
    rows = [l.split() for l in open(build / "ranges.txt") if l.strip()]
    mods = sorted((int(r[2], 16), r[0]) for r in rows)
    cur = 0
    out = []
    for _, n in mods:
        data, mask, _ = obj_data(build / f"{n}.o")
        if not data:
            continue
        at = find(img, data, mask, cur)
        if at is None:
            out.append((n, None, len(data), cur))
            continue
        if at > cur:
            out.append(("GAP", cur, at - cur, None))
        out.append((n, at, len(data), None))
        cur = at + len(data)
    if cur < dl:
        out.append(("GAP", cur, dl - cur, None))
    return out, tl, dl


def main(argv):
    build = R / "build"
    if "--build" in argv:
        build = pathlib.Path(argv[argv.index("--build") + 1])
    out, tl, dl = place(build)
    placed = sum(s for n, a, s, _ in out if n != "GAP" and a is not None)
    gaps = [(a, s) for n, a, s, _ in out if n == "GAP"]
    for n, a, s, c in out:
        if n == "GAP":
            print(f"  GAP        {tl + a:#08x} {s:6d}")
        elif a is None:
            print(f"  {n:<10} MISPLACED ({s} bytes, not found after {tl + c:#08x})")
        elif "--gaps" not in argv:
            print(f"  {n:<10} {tl + a:#08x} {s:6d}")
    print(f"  {placed} of {dl} data bytes placed ({100 * placed / dl:.2f}%), "
          f"{len(gaps)} gaps totalling {sum(s for _, s in gaps)} bytes")


if __name__ == "__main__":
    main(sys.argv[1:])
