#!/usr/bin/env python3
"""Find function starts in a GEMDOS program without relying on prologue shape.

    fnscan.py <file.prg> [--modules] [--range LO HI] [--check]

The obvious scan -- look for `link a6,#n` -- misses every leaf function that
needs no frame, and those are exactly the ones a module's internal calls reach.
This uses three independent kinds of evidence instead:

  call    the target of a jsr or bsr.  A called address is an entry point.
  reloc   a relocated long whose value lands inside the text.  The program's
          own fixup table marks every long that holds an address, so this
          finds jump tables and function pointers as well as call operands.
  after   an instruction following rts/rte/rtr/jmp/bra that no branch reaches.
          Weakest of the three, and only used where the other two are silent.

With --modules it also reports candidate module extents.  as68 shortens a call
to bsr only when the target is in the same object, so every bsr edge is an
intra-module edge; the connected components of those edges, taken as address
spans, are the modules.  That assumption was checked rather than assumed: of
every bsr in the library cluster, not one crosses a known module boundary.

Validated against the modules whose extents are already known:

    0x2f98e .. 0x2fc16    648   fileio, exact
    0x3011c .. 0x307a2   1670   doprint, exact
    0x307a2 .. 0x3080a    104   cmd2, exact
    0x2f926 .. 0x2f98e    104   inside gemdos, a subset
    0x2fcc8 .. 0x2fd64    156   inside string, a subset
    0x2ff4a .. 0x300a4    346   inside parse, a subset

and on function counts, exactly 10 in path.c's range with the right sizes, and
exactly 1 in sndplay's.  A span is a lower bound on its module: it covers only
the part of the module the bsr web reaches, and a module built with as68 -j has
no bsr at all -- path.c is one, which is why it does not appear above.

The partition must use every start, including the weak "after" ones.  Dropping
them makes it too coarse, and a call inside one module then maps back to a
start in the module before it, producing a span that straddles the boundary.
"""
import bisect, collections, pathlib, re, struct, subprocess, sys, tempfile

TERM = ("rts", "rte", "rtr", "jmp", "bra", "braw", "bras")


def load(path):
    d = pathlib.Path(path).read_bytes()
    magic, tl, dl, bl, syl = struct.unpack(">HIIII", d[:18])
    if magic != 0x601A:
        sys.exit(f"{path}: not a GEMDOS program")
    text = d[28:28 + tl]
    fix = []
    off = 28 + tl + dl + syl
    if off + 4 <= len(d):
        first, = struct.unpack(">I", d[off:off + 4])
        if first:
            pos, i = first, off + 4
            fix.append(pos)
            while i < len(d):
                b = d[i]; i += 1
                if b == 0:
                    break
                if b == 1:
                    pos += 254
                    continue
                pos += b
                fix.append(pos)
    return text, d[28 + tl:28 + tl + dl], fix, tl


def disasm(text):
    with tempfile.NamedTemporaryFile(suffix=".bin", delete=False) as f:
        f.write(text); path = f.name
    r = subprocess.run(["m68k-elf-objdump", "-D", "-b", "binary",
                        "-m", "m68k:68000", path], capture_output=True, text=True)
    out = []
    for l in r.stdout.splitlines():
        if "\t" not in l or not re.match(r"\s*[0-9a-f]+:", l):
            continue
        a = int(l.split(":")[0].strip(), 16)
        out.append((a, l.split("\t")[-1].strip()))
    return out


def scan(text, data, fix, tl):
    ins = disasm(text)
    at = {a: i for a, i in ins}
    order = [a for a, _ in ins]
    calls, branches, why = set(), set(), {}

    for a, i in ins:
        m = re.match(r"(jsr|bsr[sw]?) 0x([0-9a-f]+)$", i)
        if m:
            t = int(m.group(2), 16)
            if t < tl:
                calls.add(t); why.setdefault(t, "call")
            continue
        m = re.match(r"b[a-z]{2,3}s?w? 0x([0-9a-f]+)$", i)
        if m:
            branches.add(int(m.group(1), 16))

    # relocated longs, in text and in data, whose value lands in the text
    for p in fix:
        if p + 4 <= tl:
            v, = struct.unpack(">I", text[p:p + 4])
        elif tl <= p and p - tl + 4 <= len(data):
            v, = struct.unpack(">I", data[p - tl:p - tl + 4])
        else:
            continue
        if 0 < v < tl and v in at:
            why.setdefault(v, "reloc")

    # an instruction after a terminator that nothing branches to
    for k, (a, i) in enumerate(ins):
        if k + 1 >= len(ins):
            break
        head = i.split()[0]
        if head in TERM or re.fullmatch(r"bras?w?|braw", head):
            nxt = ins[k + 1][0]
            if nxt not in branches:
                why.setdefault(nxt, "after")
    return sorted(why), why, ins, at


def modules(starts, ins):
    """Candidate module extents from the bsr edges.

    Only modules whose internal calls came out as bsr leave a trace here: a
    module built with as68 -j calls its own functions with jsr and is
    invisible to this.  Spans are merged where they overlap, because the
    linker lays modules out contiguously and disjointly, so two components
    whose address ranges interleave have to belong to the same object.
    """
    idx = {a: k for k, a in enumerate(starts)}
    def fn(a):
        j = bisect.bisect_right(starts, a) - 1
        return starts[j] if j >= 0 else None
    par = {}
    def find(x):
        while par.setdefault(x, x) != x:
            x = par[x] = par.setdefault(par[x], par[x])
        return x
    for a, i in ins:
        m = re.match(r"bsr[sw]? 0x([0-9a-f]+)$", i)
        if not m:
            continue
        s, t = fn(a), fn(int(m.group(1), 16))
        if s is None or t is None:
            continue
        ra, rb = find(s), find(t)
        if ra != rb:
            par[ra] = rb
    comp = collections.defaultdict(list)
    for x in list(par):
        comp[find(x)].append(x)
    spans = []
    for mem in comp.values():
        mem.sort()
        j = bisect.bisect_right(starts, mem[-1])
        end = starts[j] if j < len(starts) else starts[-1]
        spans.append([mem[0], end, len(mem)])
    spans.sort()
    out = []
    for lo, hi, n in spans:
        if out and lo < out[-1][1]:          # overlapping: one object
            out[-1][1] = max(out[-1][1], hi)
            out[-1][2] += n
        else:
            out.append([lo, hi, n])
    for e in out:                            # count every function in the span
        e[2] = sum(1 for a in starts if e[0] <= a < e[1])
    return [tuple(e) for e in out]


def main(argv):
    prg = argv[0]
    text, data, fix, tl = load(prg)
    starts, why, ins, at = scan(text, data, fix, tl)
    lo, hi = 0, tl
    if "--range" in argv:
        k = argv.index("--range")
        lo, hi = int(argv[k + 1], 0), int(argv[k + 2], 0)
    sel = [a for a in starts if lo <= a < hi]
    kinds = collections.Counter(why[a] for a in sel)
    print(f"  {len(starts)} function starts in {tl} bytes of text"
          + (f"; {len(sel)} in {lo:#x}..{hi:#x}" if (lo, hi) != (0, tl) else ""))
    print("  by evidence: " + ", ".join(f"{k} {v}" for k, v in kinds.most_common()))
    if "--modules" in argv:
        print("\n  candidate modules (bsr-connected, spans merged on overlap;")
        print("   a module built with as68 -j leaves no bsr and is not seen here):")
        for a, b, n in modules(starts, ins):
            if not (lo <= a < hi):
                continue
            print(f"    {a:#08x} .. {b:#08x}   {n:>3} fns  {b - a:>6} bytes")
    elif (lo, hi) != (0, tl):
        for a in sel:
            j = starts.index(a)
            end = starts[j + 1] if j + 1 < len(starts) else tl
            print(f"    {a:#08x}  {end - a:>5} bytes  ({why[a]})  {at.get(a,'')}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
