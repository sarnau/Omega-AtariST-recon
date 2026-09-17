#!/usr/bin/env python3
"""Frame-size oracle.  Compare every `link a6,#d` the compiler emits against the
one the original emitted, across the whole library corpus.

    frames.py [--all]

COMMAND.PRG offers six frames to fit a rule to, which is how a rule that costs
half the corpus got written in the first place.  The archives hold hundreds,
built by the compiler we are trying to match, so they can settle the question
directly: for each object, pull the ordered list of link displacements out of
our text and out of the shipped text and line them up.

Only objects whose link count matches on both sides are scored -- a differing
count means the two disagree about something other than frame size, and the
pairing would be meaningless.
"""
import collections, os, pathlib, shutil, struct, subprocess, sys, tempfile

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from corpus import ALCYON, BIN, KIT, SRC, ARCHIVES, text_of, members, build

LINK_A6 = b"\x4e\x56"


def links(text):
    """Ordered link a6,#d displacements.  Scan on even boundaries only."""
    out = []
    for i in range(0, len(text) - 3, 2):
        if text[i:i + 2] == LINK_A6:
            out.append(struct.unpack(">h", text[i + 2:i + 4])[0])
    return out


def main(show_all=False):
    work = pathlib.Path(tempfile.mkdtemp(prefix="frames-"))
    ref = work / "ref"; ref.mkdir()
    mine = work / "mine"; mine.mkdir()
    deltas = collections.Counter()
    agree = objs = skipped = 0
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
                lt, lo = links(theirs), links(ours)
                if len(lt) != len(lo):
                    skipped += 1
                    continue
                if not lt:
                    continue
                objs += 1
                bad = []
                for i, (t, o) in enumerate(zip(lt, lo)):
                    deltas[o - t] += 1
                    if o != t:
                        bad.append(f"#{i} ours {o} theirs {t}")
                if bad:
                    rows.append((m, "; ".join(bad)))
                else:
                    agree += 1
    finally:
        shutil.rmtree(work, ignore_errors=True)

    if rows and (show_all or len(rows) <= 40):
        for m, s in sorted(rows):
            print(f"    {m:<14} {s}")
    total = sum(deltas.values())
    print(f"  frames: {total} link a6 sites in {objs} comparable objects"
          f" ({skipped} skipped, link count differed)")
    print(f"    objects where every frame agrees   {agree}/{objs}")
    for d, n in sorted(deltas.items()):
        tag = "  <- agree" if d == 0 else ""
        print(f"    ours - theirs = {d:+5d}   {n:5d} sites{tag}")
    return 0


if __name__ == "__main__":
    sys.exit(main("--all" in sys.argv))
