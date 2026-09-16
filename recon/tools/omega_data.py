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

--strong also checks every relocated long in a placed module's data, which
the placement search masks:
- a pointer into the module's own data must read its placement plus its
  offset;
- a pointer into the module's own text must read the module's text address
  plus its offset;
- an external must read the address the tree's objects resolve that symbol
  to in the image (tools/omega_link.py's image_addresses).
A pointer into bss is only counted, since a module's bss address is not
known here.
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


def strong(build, rows, out, tl):
    """relocated longs in each placed module's data, checked against the image"""
    sys.path.insert(0, str(R / "tools"))
    from omega_link import image_addresses
    rng = {r[0]: r[2] for r in rows}
    amap = image_addresses(build, rng)
    # functions only a data table names: each located module's own globals
    for m, base in rng.items():
        d = (build / f"{m}.o").read_bytes()
        _, otl, odl, _, osl = struct.unpack(">HIIII", d[:18])
        st = d[28 + otl + odl:28 + otl + odl + osl]
        for i in range(0, len(st), 14):
            fl, v = struct.unpack(">HI", st[i + 8:i + 14])
            if fl & 0x2000 and fl & 0x0200:
                amap.setdefault(st[i:i + 8].split(b"\0")[0].decode("latin1"),
                                int(base, 16) + v)
    # data a table points at: each placed module's own data globals, whose
    # symbol value is an offset into its data
    for n, at, size, _ in out:
        if n == "GAP" or at is None:
            continue
        d = (build / f"{n}.o").read_bytes()
        _, otl, odl, _, osl = struct.unpack(">HIIII", d[:18])
        st = d[28 + otl + odl:28 + otl + odl + osl]
        for i in range(0, len(st), 14):
            fl, v = struct.unpack(">HI", st[i + 8:i + 14])
            if fl & 0x2000 and fl & 0x0400:
                amap.setdefault(st[i:i + 8].split(b"\0")[0].decode("latin1"), tl + at + v)
    img, _, _, _ = image()
    bad = nbss = 0
    for n, at, size, _ in out:
        if n == "GAP" or at is None:
            continue
        d = (build / f"{n}.o").read_bytes()
        _, otl, odl, obl, osl = struct.unpack(">HIIII", d[:18])
        data = d[28 + otl:28 + otl + odl]
        rel = d[28 + otl + odl + osl:]
        drel = rel[otl:otl + odl]
        st = d[28 + otl + odl:28 + otl + odl + osl]
        syms = [st[i:i + 8].split(b"\0")[0].decode("latin1") for i in range(0, len(st), 14)]
        for k in range(0, odl - 2, 2):
            hi, = struct.unpack(">H", drel[k:k + 2])
            if hi & 7 != 5:
                continue
            lo, = struct.unpack(">H", drel[k + 2:k + 4])
            kind = lo & 7
            have, = struct.unpack(">I", data[k:k + 4])
            got, = struct.unpack(">I", img[at + k:at + k + 4])
            want = None
            if kind == 1:
                want = tl + at + have      # as68 stores an offset into the module's data
            elif kind == 2:
                want = int(rng[n], 16) + have
            elif kind == 3:
                nbss += 1
                continue
            elif kind == 4:
                name = syms[lo >> 3] if (lo >> 3) < len(syms) else None
                if name in amap:
                    want = (amap[name] + have) & 0xffffffff
                else:
                    print(f"  {n}: {tl + at + k:#08x} external {name} has no known address")
                    bad += 1
                    continue
            if want is not None and got != want:
                print(f"  {n}: {tl + at + k:#08x} reads {got:#08x}, expected {want:#08x}")
                bad += 1
    print(f"  strong: {bad} wrong relocated longs ({nbss} bss pointers not checked)")
    return bad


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
    return out, tl, dl, rows


def main(argv):
    build = R / "build"
    if "--build" in argv:
        build = pathlib.Path(argv[argv.index("--build") + 1])
    out, tl, dl, rows = place(build)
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
    if "--strong" in argv and strong(build, rows, out, tl):
        sys.exit(1)


if __name__ == "__main__":
    main(sys.argv[1:])
