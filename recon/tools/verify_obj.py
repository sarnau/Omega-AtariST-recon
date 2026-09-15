"""Compare one Alcyon object against OMEGA.PRG at a given text offset.

    python3 tools/verify_obj.py mymod.o 0x19bcc [--strong [--src mymod.c]]

Prints `size N`, one line per differing word, and `unmasked mismatches: K`.
Words the object's relocation stream marks are masked, exactly as
omega_verify.py masks them when it locates committed modules.

The masked comparison has a known trap: two functions that differ only in a
call target match each other, and a small function matches anything of its
shape.  --strong closes it without needing a link map.  Every relocated
longword is resolved from the object's own symbol table and relocation stream
and checked against the image:

  * every use of one external symbol must read the SAME address in the image
    -- a jsr to _foo at one site and to some other routine at another is a
    wrong name, however well the bytes around it match;
  * a text-relative long must equal base + its offset in the object;
  * where the source beside the object gives an EXTERN an address comment,
    the address the image holds must agree with it.

The GEMDOS program stores absolute longs relative to text start, which is also
the offset scheme recon uses, so image longs compare directly with addresses.

This tool lives in the repository on purpose.  It was first written into
/tmp and a reboot deleted it along with every agent brief.
"""
import pathlib, re, struct, sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from omega_verify import prog_text, obj_words  # noqa: E402

PRG = pathlib.Path(__file__).resolve().parents[2] / "Omega Game Code" / "OMEGA.PRG"


def symbols(d):
    """the object's symbol table as a list of (name, flags, value)"""
    _, tl, dl, bl, syl = struct.unpack(">HIIII", d[:18])
    st = d[28 + tl + dl:28 + tl + dl + syl]
    return [(st[i:i + 8].split(b"\0")[0].decode("latin1"),
             *struct.unpack(">HI", st[i + 8:i + 14]))
            for i in range(0, len(st) - 13, 14)]


def extern_comments(src):
    """EXTERN name -> address, from `EXTERN ... name...; /* 0xADDR` comments"""
    out = {}
    if not src.exists():
        return out
    for m in re.finditer(r"^EXTERN\b[^;]*?\b(\w+)\s*(?:\(\s*\)|\[[^\]]*\])*\s*;"
                         r"[^\n]*?0x([0-9a-fA-F]+)", src.read_text(), re.M):
        out["_" + m.group(1)[:7]] = int(m.group(2), 16)
    return out


def strong(obj, base, text, src=None):
    d = obj.read_bytes()
    _, tl, dl, bl, syl = struct.unpack(">HIIII", d[:18])
    rel = d[28 + tl + dl + syl:]
    syms = symbols(d)
    want = extern_comments(src or obj.with_suffix(".c"))
    seen, bad = {}, 0
    nw = tl // 2
    for i in range(nw - 1):
        hi, = struct.unpack(">H", rel[2 * i:2 * i + 2])
        if hi & 7 != 5:
            continue
        lo, = struct.unpack(">H", rel[2 * i + 2:2 * i + 4])
        kind, off = lo & 7, 2 * i
        got, = struct.unpack(">I", text[base + off:base + off + 4])
        have, = struct.unpack(">I", d[28 + off:28 + off + 4])
        if kind == 2:
            if got != base + have:
                print(f"  {base + off:#07x}  text-relative long reads {got:#07x}, "
                      f"expected {base + have:#07x}")
                bad += 1
        elif kind == 4:
            name = syms[lo >> 3][0] if (lo >> 3) < len(syms) else f"#{lo >> 3}"
            # the object holds the addend (strtx[1], a struct field) and the
            # image holds symbol + addend, so the symbol is the difference
            seen.setdefault(name, set()).add((got - have) & 0xffffffff)
    for name, addrs in sorted(seen.items()):
        if len(addrs) > 1:
            print(f"  {name}: its uses read {len(addrs)} different addresses "
                  f"({', '.join(f'{a:#07x}' for a in sorted(addrs))}) -- a wrong name")
            bad += 1
        a = min(addrs)
        if name[:8] in want and want[name[:8]] != a:
            print(f"  {name}: the image holds {a:#07x} but the source's EXTERN "
                  f"comment says {want[name[:8]]:#07x}")
            bad += 1
    print(f"externals resolved: {len(seen)} "
          + " ".join(f"{n}={min(a):#07x}" for n, a in sorted(seen.items())))
    print(f"strong mismatches: {bad}")
    return bad


def main(argv):
    if len(argv) < 2:
        sys.exit(__doc__)
    obj, base = pathlib.Path(argv[0]), int(argv[1], 0)
    text, _ = prog_text(PRG)
    words, mask = obj_words(obj)
    if words is None:
        sys.exit(f"{obj}: not an Alcyon object")
    print(f"size {len(words) * 2}")
    bad = 0
    for i, (w, m) in enumerate(zip(words, mask)):
        a = base + 2 * i
        img, = struct.unpack(">H", text[a:a + 2]) if a + 2 <= len(text) else (None,)
        if not m and w != img:
            print(f"  {a:#07x} ours {w:04x} theirs {img if img is None else format(img, '04x')}")
            bad += 1
    print(f"unmasked mismatches: {bad}")
    if "--strong" in argv:
        src = argv[argv.index("--src") + 1] if "--src" in argv else None
        bad += strong(obj, base, text, src and pathlib.Path(src))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
