#!/usr/bin/env python3
"""Count the two ways of forming the address of a frame object, in our objects
and in the shipped ones.

    leascan.py

    lea d(a6),An   0x41ee | (An << 9)      what the original binary does
    move.l a6,Dn   0x200e | (Dn << 9)      what canon.c's ADDR->ADD rewrite gives

canon.c turns ADDR of a REGOFF symbol into ADD(reg, offset), so the address of a
parameter comes out as a move plus an addq rather than a lea.  Whether that is a
defect or just Origin's revision is a question for the corpus.
"""
import collections, pathlib, shutil, struct, subprocess, sys, tempfile
sys.path.insert(0, str(pathlib.Path(__file__).parent))
from corpus import BIN, KIT, SRC, ARCHIVES, text_of, members, build


def count(text):
    lea = mov = 0
    for i in range(0, len(text) - 1, 2):
        w = struct.unpack(">H", text[i:i + 2])[0]
        if (w & 0xF1FF) == 0x41EE:          # lea d(a6),An
            lea += 1
        if (w & 0xF1FF) == 0x200E:          # move.l a6,Dn
            mov += 1
    return lea, mov


def main():
    work = pathlib.Path(tempfile.mkdtemp(prefix="lea-"))
    ref = work / "ref"; ref.mkdir()
    mine = work / "mine"; mine.mkdir()
    tl = tm = ol = om = 0
    rows = []
    try:
        for arc in ARCHIVES:
            a = KIT / arc
            if not a.exists():
                continue
            shutil.copy(a, ref / arc)
            for m in members(ref / arc, ref):
                csrc = SRC / "libsrc" / (m[:-2] + ".c")
                if not csrc.exists():
                    continue
                subprocess.run([str(BIN / "ar68"), "x", arc, m],
                               cwd=ref, capture_output=True)
                theirs = text_of(ref / m)
                obj = build(csrc, mine)
                ours = text_of(obj) if obj else None
                if theirs is None or ours is None:
                    continue
                a1, b1 = count(theirs); a2, b2 = count(ours)
                tl += a1; tm += b1; ol += a2; om += b2
                if (a1, b1) != (a2, b2):
                    rows.append((m, f"shipped lea={a1} mov={b1}   ours lea={a2} mov={b2}"))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    for m, s in sorted(rows):
        print(f"    {m:<14} {s}")
    print(f"  shipped: lea d(a6),An = {tl}   move.l a6,Dn = {tm}")
    print(f"  ours:    lea d(a6),An = {ol}   move.l a6,Dn = {om}")
    print(f"  objects where the two counts differ: {len(rows)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
