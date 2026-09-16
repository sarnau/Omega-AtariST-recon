#!/usr/bin/env python3
"""Trial-link every OMEGA.PRG module and measure the layout against the image.

    omega_link.py [--build DIR] [--keep DIR]

The modules are linked in text order (build/ranges.txt) with link68
[SYMBOLS,UNDEFINED], so symbols no module defines yet do not stop the link.
The linked symbol table then says where every defined data and bss symbol
landed.  Each is compared, as an offset from its segment's base, with the
address the tree's objects resolve it to in the image (their relocations,
read by verify_obj.py).

The bss has two regions (see the head of bssgen.py): each file's own bss in
link order from 0x36488, then the commons from 0x38eb2.  A symbol at the
right offset is laid out; one elsewhere is not yet.

link68 needs its [UNDEFINED] option for this and was rebuilt with room for
more than 256 input files.
"""
import json, pathlib, re, shutil, struct, subprocess, sys, tempfile
import concurrent.futures as cf

R = pathlib.Path(__file__).resolve().parents[1]
PRG = R.parent / "Omega Game Code" / "OMEGA.PRG"
BIN = R / "toolchain" / "bin"
IMG_DATA, IMG_BSS = 0x30b90, 0x36488


def image_addresses(build, rng):
    """symbol -> image address, from each object's resolved externals"""
    def one(m):
        out = subprocess.run(["python3", str(R / "tools" / "verify_obj.py"),
                              str(build / f"{m}.o"), rng[m], "--strong"],
                             capture_output=True, text=True).stdout
        r = re.search(r"externals resolved: \d+ (.*)", out)
        return r.group(1).split() if r else []
    amap = {}
    with cf.ThreadPoolExecutor(8) as ex:
        for ext in ex.map(one, rng):
            for e in ext:
                s, a = e.split("=")
                amap.setdefault(s, int(a, 16))
    return amap


def main(argv):
    build = R / "build"
    if "--build" in argv:
        build = pathlib.Path(argv[argv.index("--build") + 1])
    rows = [l.split() for l in open(build / "ranges.txt") if l.strip()]
    rng = {r[0]: r[2] for r in rows}
    objs = [r[0] + ".o" for r in sorted(rows, key=lambda r: int(r[2], 16))]
    # bss-only modules have no text to place; commons.s is linked last.
    if (build / "commons.o").exists():
        objs.append("commons.o")

    work = pathlib.Path(tempfile.mkdtemp(prefix="omlink-"))
    for o in objs:
        shutil.copy(build / o, work / o)
    lines, cur = [], "omega.68k ="
    for o in objs:
        sep = " " if cur.endswith("=") else ","
        if len(cur) + len(o) > 200:
            lines.append(cur + ",")
            cur, sep = "", ""
        cur += sep + o
    lines.append(cur)
    (work / "cmd.lnk").write_text("\n".join(lines) + "\n")
    r = subprocess.run([str(BIN / "link68"), "[SYMBOLS,UNDEFINED,COMMAND[cmd.lnk]]"],
                       cwd=work, capture_output=True, text=True)
    if r.returncode or not (work / "omega.68k").exists():
        sys.exit("link68 failed:\n" + r.stdout[-2000:] + r.stderr[-2000:])

    d = (work / "omega.68k").read_bytes()
    _, tl, dl, bl, sl = struct.unpack(">HIIII", d[:18])
    st = d[28 + tl + dl:28 + tl + dl + sl]
    dbase, bbase = tl, (tl + dl + 1) & ~1
    amap = image_addresses(build, rng)
    res = {"data": [0, 0], "bss": [0, 0]}
    wrong = []
    for i in range(0, len(st), 14):
        nm = st[i:i + 8].split(b"\0")[0].decode("latin1")
        f, v = struct.unpack(">HI", st[i + 8:i + 14])
        if not f & 0x2000 or nm not in amap:
            continue
        if f & 0x0100:
            seg, got, want = "bss", v - bbase, amap[nm] - IMG_BSS
        elif f & 0x0400:
            seg, got, want = "data", v - dbase, amap[nm] - IMG_DATA
        else:
            continue
        ok = got == want
        res[seg][0 if ok else 1] += 1
        if not ok:
            wrong.append((seg, want, nm, got))
    print(f"  linked: text {tl:#x} data {dl:#x} bss {bl:#x} (image 0x30b90 0x58f8 0x4b68)")
    for seg in ("data", "bss"):
        print(f"  {seg}: {res[seg][0]} symbols at their image offset, {res[seg][1]} elsewhere")
    for seg, want, nm, got in sorted(wrong)[:40]:
        print(f"    {seg} {nm:<10} image +{want:#x}, linked +{got:#x}")
    if "--keep" in argv:
        shutil.copytree(work, argv[argv.index("--keep") + 1], dirs_exist_ok=True)
    shutil.rmtree(work)


if __name__ == "__main__":
    main(sys.argv[1:])
