#!/usr/bin/env python3
"""
namecheck.py - link-level name hazards the byte comparison cannot see.

Alcyon keeps eight characters of a symbol including the leading underscore,
so only seven source characters are significant.  Two names that look plainly
different can end up as one external symbol, and every reference in this tree
is a relocated word -- the object bytes are identical either way, and only the
link would ever notice.  txtres.c carried two such functions for several
rounds, and mouse.c and unscale.c named the same global two different ways.

Checks, over every recon/omega/*.c:
  1. two definitions whose names truncate together
  2. two EXTERN declarations -- functions or variables -- whose names
     truncate together, which is the case the earlier check missed
  3. a name declared EXTERN with two different types
"""
import re, sys, pathlib, collections

DEF = re.compile(r'^(?:VOID|WORD|LONG|BYTE|UBYTE|UWORD|BOOLEAN|BYTE \*|WORD \*)\s*(\w+)\s*\(', re.M)
EXT = re.compile(r'^EXTERN\s+(.+?)\s*\**\s*(\w+)\s*(?:\(\s*\)|\[\s*\])?\s*;', re.M)

def main(root):
    defs = collections.defaultdict(set)
    exts = collections.defaultdict(set)
    types = collections.defaultdict(set)
    for p in sorted(pathlib.Path(root).glob('*.c')):
        src = p.read_text()
        for m in DEF.finditer(src):
            defs[("_" + m.group(1))[:8]].add((p.name, m.group(1)))
        for m in EXT.finditer(src):
            exts[("_" + m.group(2))[:8]].add((p.name, m.group(2)))
            types[m.group(2)].add(m.group(1).strip())
    bad = 0
    for k, v in sorted(defs.items()):
        if len(set(n for _, n in v)) > 1:
            print(f"  definitions truncate together as {k}: {sorted(v)}"); bad += 1
    for k, v in sorted(exts.items()):
        if len(set(n for _, n in v)) > 1:
            print(f"  externs truncate together as {k}: {sorted(v)}"); bad += 1
    for n, t in sorted(types.items()):
        if len(t) > 1:
            print(f"  {n} is declared EXTERN with {len(t)} types: {sorted(t)}"); bad += 1
    print("  no name hazards" if not bad else f"  {bad} hazard(s)")
    return 1 if bad else 0

if __name__ == "__main__":
    sys.exit(main(sys.argv[1] if len(sys.argv) > 1 else "omega"))
