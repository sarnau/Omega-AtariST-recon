#!/usr/bin/env python3
"""Find Alcyon library modules inside a linked program.

    libmatch.py <file.prg>

OMEGA.PRG carries no symbol table, so nothing says where its functions begin or
what they were called.  But a large part of any Alcyon program is the library,
and the kit ships it as object archives: take each member -- the binaries the
linker actually consumed -- and look for its text in the program.

Every absolute address differs between an object and the linked image, so the
comparison masks the words the object's own relocation table marks.  What is
left -- opcodes, immediates, frame offsets, PC-relative branches -- is enough to
identify a module, and a hit means those bytes are already reconstructed.
"""
import os, pathlib, shutil, struct, subprocess, sys, tempfile
sys.path.insert(0, str(pathlib.Path(__file__).parent))
from corpus import BIN, KIT, ARCHIVES, members


def obj_text_and_mask(p):
    """text as words, plus a per-word flag for 'this word needs a fixup'.

    DRI relocation types (sendc68.h): 0 is an absolute data word and 7 the first
    word of an instruction -- neither moves.  1-6 are data, text, bss, external,
    the upper word of a long, and a pc-relative external, and every one of those
    differs between the object and the linked image."""
    d = pathlib.Path(p).read_bytes()
    if len(d) < 18 or d[:2] != b"\x60\x1a":
        return None, None
    _, tl, dl, bl, syl = struct.unpack(">HIIII", d[:18])
    text = d[28:28 + tl]
    rel = d[28 + tl + dl + syl:]
    nw = tl // 2
    words = list(struct.unpack(f">{nw}H", text[:nw * 2]))
    mask = [False] * nw
    for i in range(min(nw, len(rel) // 2)):
        if struct.unpack(">H", rel[2 * i:2 * i + 2])[0] & 7 not in (0, 7):
            mask[i] = True
    return words, mask


def find(hay, words, mask):
    """positions (in words) where words match hay outside the mask"""
    anchors = [i for i, m in enumerate(mask) if not m][:4]
    if not anchors:
        return []
    a0 = anchors[0]
    first = words[a0]
    out = []
    start = 0
    n = len(words)
    while True:
        try:
            j = hay.index(first, start)
        except ValueError:
            break
        start = j + 1
        base = j - a0
        if base < 0 or base + n > len(hay):
            continue
        if all(hay[base + i] == words[i] for i in anchors):
            if all(m or hay[base + i] == w for i, (w, m) in enumerate(zip(words, mask))):
                out.append(base)
    return out


def needles(work):
    """(name, object path) for every member of the kit's shipped archives"""
    ref = work / "ref"; ref.mkdir(exist_ok=True)
    out = []
    for arc in ARCHIVES:
        a = KIT / arc
        if not a.exists():
            continue
        shutil.copy(a, ref / arc)
        for m in members(ref / arc, ref):
            subprocess.run([str(BIN / "ar68"), "x", arc, m],
                           cwd=ref, capture_output=True)
            if (ref / m).exists():
                out.append((f"{arc}({m})", ref / m))
    return out


def main(prg, minsize=48):
    d = pathlib.Path(prg).read_bytes()
    tl, = struct.unpack(">I", d[2:6])
    text = d[28:28 + tl]
    hay = list(struct.unpack(f">{tl // 2}H", text[:tl // 2 * 2]))

    work = pathlib.Path(tempfile.mkdtemp(prefix="libmatch-"))
    hits, misses, small, ambig = [], 0, 0, 0
    try:
        for name, obj in needles(work):
            words, mask = obj_text_and_mask(obj)
            if not words:
                continue
            if len(words) * 2 < minsize:
                small += 1
                continue
            at = find(hay, words, mask)
            if len(at) == 1:
                hits.append((name, len(words) * 2, at))
            elif at:
                ambig += 1
            else:
                misses += 1
    finally:
        shutil.rmtree(work, ignore_errors=True)

    hits.sort(key=lambda h: h[2][0])
    total = 0
    for name, size, at in hits:
        total += size
        where = ", ".join(f"{a * 2:#08x}" for a in at[:3])
        print(f"    {name:<12} {size:>6} bytes  at {where}")
    print(f"\n  {len(hits)} library modules located, {total} bytes of "
          f"{tl} ({100 * total // tl}% of the text)")
    print(f"  {misses} not found, {ambig} matched in more than one place, "
          f"{small} skipped as too small")
    return 0


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    mn = int(sys.argv[sys.argv.index("--min") + 1]) if "--min" in sys.argv else 48
    sys.exit(main(args[0], mn))
