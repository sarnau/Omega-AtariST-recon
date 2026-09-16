#!/usr/bin/env python3
"""
namecheck.py - link-level name hazards the byte comparison cannot see.

Alcyon keeps eight characters of a symbol including the leading underscore,
so only seven source characters are significant.  Two names that look plainly
different can end up as one external symbol, and every reference in this tree
is a relocated word -- the object bytes are identical either way, and only the
link would ever notice.  txtres.c carried two such functions for several
rounds, and mouse.c and unscale.c named the same global two different ways.

Every symbol in the tree is gathered into one namespace, keyed by its
truncation, and carries a kind: fun or var.  A hazard is two different names
sharing a key, or one name used with two kinds -- a function in one module and
a variable in another links as a single symbol and silently resolves to
whichever the linker saw first.

Hand-written .s modules are read too.  They define real symbols with .globl,
they are half the graphics and sound layer, and leaving them out was how a
function and a global came to share a name across a .c/.s boundary.

The address checks below close what used to be the gap here.  Most EXTERNs
carry the address they refer to in a trailing comment, and that is enough to
catch the two failures the truncation check cannot:

  one address, two names -- links cleanly in isolation and fails only when
  both modules meet.  fixmenu.c and teamsel.c named 0x2271a two ways; ldfld.c
  called 0x39142/0x390e2 viewx/viewy where five modules say curcol/currow.

  one name, two addresses -- worse, because it links and calls the wrong
  routine.  Two modules each reconstructed a function and named it tnkturn;
  two others each named theirs drwshot.

A declaration with no address comment cannot take part, so those are counted
and the names that never appear with an address anywhere are listed: they are
the tree's remaining blind spot, and every defect of this kind found so far
hid in exactly that shape.

A *definition* carries no address comment either, and that was its own hole:
rdtnk.c defined rdtnk at 0x1e4b2 while simstrt.c declared rdtnk at 0x1e1fc,
its sibling loader.  One name, two functions -- it links and calls the wrong
one -- and the check above could not see it, because the definition
contributed no address and only one declaration existed.  It surfaced a commit
later, when a second module happened to declare the other address.

So when a ranges file is passed (make names builds one from omega_verify's own
output), every name defined in a module must be declared at an address inside
that module.  That needs no comment on the definition and no convention in the
header: the address comes from where the linked object actually lands.
"""
import re, sys, pathlib, collections, struct

DEF  = re.compile(r'^(?:VOID|WORD|LONG|BYTE|UBYTE|UWORD|BOOLEAN|BYTE \*|WORD \*)\s*(\w+)\s*\(', re.M)
EXT  = re.compile(r'^EXTERN\s+(.+?)\s*\**\s*(\w+)\s*(?:\(\s*\)|\[\s*\])?\s*;', re.M)
GLOB = re.compile(r'^\s*\.globl\s+_(\w+)', re.M)
# DEF also matches a forward declaration -- `VOID skip();' in endpage.c -- and
# for the range check that is a false positive, because the declaration names
# another module's function.  A real K&R definition leaves its parameter list
# open at the end of the line.  This is the trap that nearly had string.c's
# `VOID strcpy();' rewritten across fifteen files.
DEFN = re.compile(r'^(?:VOID|WORD|LONG|BYTE|UBYTE|UWORD|BOOLEAN|BYTE \*|WORD \*)'
                  r'\s*(\w+)\s*\([^;]*$', re.M)
# Addresses where two names are deliberate.  numtank is simcpu[0]: a BYTE that
# is also the first element of the 272-byte block, and loadsim.c declares both
# on purpose, saying so.  An entry here must be a documented alias, never a
# collision someone could not be bothered to fix.
# 0x392aa likewise: rdstat.c and wrtstat.c reach the 48-byte status record as
# BYTE simstat[], but simover() at 0x1c754 reads its first field as a word
# (cmpi.w #5120,0x392aa at 0x1c766), which a BYTE array cannot express.
ALIAS = {0x38f90, 0x392aa}

EXTA = re.compile(r'^EXTERN\s+(.+?)\s*\**\s*(\w+)\s*(?:\(\s*\)|\[[^\]]*\](?:\[[^\]]*\])?)?\s*;(.*)$', re.M)
ADDR = re.compile(r'0x([0-9a-f]+)')
LABL = re.compile(r'^_(\w+):', re.M)


def main(root, ranges=None):
    # key -> {(name, kind, where)}
    seen = collections.defaultdict(set)
    types = collections.defaultdict(set)

    # the shared headers (menu.h, string.h, ...) declare names too
    sources = sorted(pathlib.Path(root).glob('*.c')) + sorted(pathlib.Path(root).glob('*.h'))
    for p in sources:
        src = p.read_text()
        for m in DEF.finditer(src):
            seen[("_" + m.group(1))[:8]].add((m.group(1), 'fun', p.name))
        for m in EXT.finditer(src):
            n, t = m.group(2), m.group(1).strip()
            kind = 'fun' if re.search(r'\b' + re.escape(n) + r'\s*\(\s*\)', m.group(0)) else 'var'
            seen[("_" + n)[:8]].add((n, kind, p.name))
            # Only a variable's type has to agree across modules: its width
            # and signedness decide the access.  A function's declared return
            # type decides how the *caller* reads d0 and is legitimately
            # per-module -- screxit needs WORD trap14() where its neighbours
            # need LONG, and both reproduce their own bytes.
            if kind == 'var':
                types[n].add(t)

    for p in sorted(pathlib.Path(root).glob('*.s')):
        src = p.read_text()
        lab = set(LABL.findall(src))
        # A label in a data or bss section names a variable, not code.
        sect, varlab = 'text', set()
        for line in src.splitlines():
            m = re.match(r'\s*\.?(text|data|bss)\b', line)
            if m:
                sect = m.group(1)
            m = LABL.match(line)
            if m and sect != 'text':
                varlab.add(m.group(1))
        for n in set(GLOB.findall(src)) | lab:
            # A .globl carrying a label in this file defines it; a .globl
            # without one is an outward reference and says nothing about
            # what the symbol is, so it gets no kind and only takes part
            # in the truncation check.
            kind = ('var' if n in varlab else 'fun') if n in lab else None
            seen[("_" + n)[:8]].add((n, kind, p.name))

    # A bare .globl carries no kind, so the entries are not orderable as
    # raw tuples: both reports below compare (name, kind, file) and reach
    # the kind whenever the names tie, which is always in the second one.
    # Sorting on a coerced key keeps the diagnostic printable.
    srt = lambda v: sorted(v, key=lambda e: (e[0], e[1] or "", e[2]))

    bad = 0
    for k, v in sorted(seen.items()):
        names = sorted(set(n for n, _, _ in v))
        if len(names) > 1:
            print(f"  {len(names)} names truncate together as {k}: "
                  + ", ".join(f"{n} ({w})" for n, _, w in srt(v)))
            bad += 1
            continue
        kinds = set(kd for _, kd, _ in v if kd)
        if len(kinds) > 1:
            print(f"  {names[0]} is both function and variable: "
                  + ", ".join(f"{kd} in {w}" for _, kd, w in srt(v)))
            bad += 1
    # ---- address hazards -------------------------------------------------
    # An EXTERN usually records the address it refers to in a trailing
    # comment.  Where it does, the name and the address must agree across the
    # whole tree in both directions.
    a2n, n2a, noaddr = collections.defaultdict(set), collections.defaultdict(set), []
    for p in sources:
        for m in EXTA.finditer(p.read_text()):
            name, rest = m.group(2), m.group(3)
            hit = ADDR.search(rest)
            if hit:
                a = int(hit.group(1), 16)
                a2n[a].add((name, p.name)); n2a[name].add((a, p.name))
            else:
                noaddr.append((name, p.name))
    # a declaration with no comment still counts if the same name is placed
    # somewhere else in the tree
    for name, where in noaddr:
        for a, _ in n2a.get(name, ()):
            a2n[a].add((name, where))
    for a, v in sorted(a2n.items()):
        if len({n for n, _ in v}) > 1 and a not in ALIAS:
            print(f"  {a:#07x} has {len({n for n, _ in v})} names: "
                  + ", ".join(f"{n} ({w})" for n, w in sorted(v)))
            bad += 1
    for n, v in sorted(n2a.items()):
        if len({a for a, _ in v}) > 1:
            print(f"  {n} is used for {len({a for a, _ in v})} addresses: "
                  + ", ".join(f"{a:#07x} ({w})" for a, w in sorted(v)))
            bad += 1
    blind = sorted({n for n, _ in noaddr if n not in n2a})
    if blind:
        print(f"  {len(blind)} name(s) never carry an address comment anywhere, "
              f"so the address checks cannot see them:")
        for i in range(0, len(blind), 8):
            print("    " + " ".join(blind[i:i + 8]))

    # ---- a defined name must be declared inside its own module -----------
    # The definition carries no address, so it took a second declaration
    # elsewhere to expose rdtnk naming both 0x1e4b2 and 0x1e1fc.  With the
    # module ranges in hand one declaration is enough.
    mods = {}
    if ranges:
        for line in pathlib.Path(ranges).read_text().splitlines():
            f = line.split()
            if len(f) == 3 and f[2].startswith("0x"):
                mods[f[0]] = (int(f[2], 16), int(f[1]))
        for p in sorted(pathlib.Path(root).glob('*.c')):
            rng = mods.get(p.stem)
            if not rng:
                continue
            lo, hi = rng[0], rng[0] + rng[1]
            for m in DEFN.finditer(p.read_text()):
                for a, where in sorted(n2a.get(m.group(1), ())):
                    if not (lo <= a < hi):
                        print(f"  {m.group(1)} is defined in {p.name} "
                              f"({lo:#07x}..{hi:#07x}) but {where} declares it "
                              f"at {a:#07x}, outside that module")
                        bad += 1

    # ---- an EXTERN naming a reconstructed address must name its symbol ----
    # The three checks above all key on NAMES, so they are blind to the case
    # that has now broken the link three times: one module defines ButEnter
    # and another declares butenter for the same address.  Two different
    # names collide with nothing, and a definition carries no address
    # comment, so nothing fires -- yet the caller references a symbol no
    # object defines.  Here the objects settle it: if an EXTERN's address
    # falls inside a module we build, that module's object must define that
    # very symbol.
    if ranges:
        objdir = pathlib.Path(ranges).parent
        defs = {}
        for o in sorted(objdir.glob("*.o")):
            d = o.read_bytes()
            if len(d) < 28:
                continue
            _, tl, dl, bl, syl = struct.unpack(">HIIII", d[:18])
            st = d[28 + tl + dl:28 + tl + dl + syl]
            for i in range(0, len(st) - 13, 14):
                nm = st[i:i + 8].split(b"\0")[0].decode("latin1")
                flags, = struct.unpack(">H", st[i + 8:i + 10])
                if nm.startswith("_") and (flags & 0x8000) and not (flags & 0x0800):
                    defs.setdefault(o.stem, set()).add(nm[1:])
        for name, v in sorted(n2a.items()):
            for a, where in sorted(v):
                for mod, (lo, sz) in mods.items():
                    # the symbol table holds the truncation, not the source
                    # name: eight characters including the underscore, so
                    # ButCatWord is stored as ButCatW.  Compare truncations.
                    if lo <= a < lo + sz and mod in defs \
                            and name.lstrip("_")[:7] not in {d[:7] for d in defs[mod]}:
                        near = sorted(n for n in defs[mod]
                                      if n[:4].lower() == name.lstrip("_")[:4].lower())
                        print(f"  {where} declares {name} at {a:#07x}, inside {mod}, "
                              f"but {mod}.o defines no such symbol"
                              + (f" (it defines {', '.join(near)})" if near else ""))
                        bad += 1

    for n, t in sorted(types.items()):
        if len(t) > 1:
            print(f"  {n} is declared EXTERN with {len(t)} types: {sorted(t)}")
            bad += 1

    print("  no name hazards" if not bad else f"  {bad} hazard(s)")
    return 1 if bad else 0


if __name__ == "__main__":
    # This takes a DIRECTORY, not a file list.  Handed "omega/*.c" by a shell
    # glob it used to scan argv[1] as a directory, find nothing, and report a
    # clean tree -- which it did, silently, for a whole session.  Refuse that.
    arg = sys.argv[1] if len(sys.argv) > 1 else "omega"
    if not pathlib.Path(arg).is_dir():
        sys.exit(f"namecheck.py takes a directory, not a file: {arg!r}\n"
                 f"  try: python3 tools/namecheck.py omega")
    if len(sys.argv) > 3:
        sys.exit(f"namecheck.py takes a directory and an optional ranges file; "
                 f"got {len(sys.argv)-1} arguments.\n"
                 f"  a shell glob was probably expanded -- try: "
                 f"python3 tools/namecheck.py omega")
    sys.exit(main(arg, sys.argv[2] if len(sys.argv) > 2 else None))
