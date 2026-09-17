#!/usr/bin/env python3
"""Extract every call site in a program, with how its arguments were delivered.

    callsites.py [--dump N]

The argument-slot rule is the last flag still derived from COMMAND.PRG's eight
frames, and it is wrong: OMEGA.PRG has frames carrying locals and a slot, and
puts longs in the slot as often as words.  Rather than argue from single sites,
this reads every call in the program and records what can be seen at it:

  frame     the enclosing `link a6,#d` displacement
  slot      the size of a write to `%sp@` -- the argument slot -- if any
  pushed    bytes cleaned up after the call, i.e. what went on the stack
  last      size of the last thing written before the call

Arguments are pushed right to left, so the last argument ends up highest and is
the one a slot can hold.  Cleanup is `addq #n,sp`, `lea n(sp),sp` or `adda`.
"""
import re, subprocess, sys
from collections import Counter

ADDR  = re.compile(r"^\s*([0-9a-f]+):")
LINK  = re.compile(r"\tlinkw %fp,#(-?\d+)")
CALL  = re.compile(r"\t(jsr|bsr[sw]?) ")
SLOT  = re.compile(r"\tmove([bwl]) ([^,]+),%sp@$")
PUSH  = re.compile(r"\t(move([bwl])|pea|clr([bwl])) .*%sp@-$|\tpea ")
CLEAN = re.compile(r"\t(addql? #(\d+),%sp|lea %sp@\((\d+)\),%sp|addal? #(\d+),%sp)")
SIZE  = {"b": 2, "w": 2, "l": 4}


def main(dump=0):
    dis = subprocess.run(["m68k-elf-objdump", "-D", "-b", "binary",
                          "-m", "m68k:68000", "/tmp/omega_text.bin"],
                         capture_output=True, text=True).stdout.splitlines()
    lines = [(int(m.group(1), 16), l) for l in dis if (m := ADDR.match(l))]

    frame = None
    last_call = -1
    rows = []
    for i, (a, l) in enumerate(lines):
        m = LINK.search(l)
        if m:
            frame = int(m.group(1))
            last_call = i
        if not CALL.search(l):
            continue
        # the slot write, if any, since the previous call in this frame
        slot = None
        for j in range(i - 1, max(last_call, i - 30), -1):
            s = SLOT.search(lines[j][1])
            if s:
                slot = SIZE[s.group(1)]
                break
        pushed = 0
        for j in (i + 1, i + 2):
            if j < len(lines):
                c = CLEAN.search(lines[j][1])
                if c:
                    pushed = int(next(g for g in c.groups()[1:] if g))
                    break
                if CALL.search(lines[j][1]):
                    break
        rows.append((a, frame, slot, pushed))
        last_call = i

    print(f"  {len(rows)} call sites in OMEGA.PRG\n")
    withslot = [r for r in rows if r[2]]
    print(f"  {len(withslot)} deliver an argument in the (sp) slot, "
          f"{len(rows) - len(withslot)} push everything\n")

    print("  slot size against bytes also pushed:")
    t = Counter((r[2], r[3]) for r in withslot)
    for (s, p), n in sorted(t.items()):
        print(f"    slot {s}  pushed {p:>3}   {n}")

    print("\n  calls that push everything, by bytes pushed:")
    t2 = Counter(r[3] for r in rows if not r[2])
    for p, n in sorted(t2.items()):
        print(f"    pushed {p:>3}   {n}")

    print("\n  enclosing frame, slot-using calls vs not:")
    fs = Counter("slot" if r[2] else "push" for r in rows if r[1] == 0)
    fl = Counter("slot" if r[2] else "push" for r in rows if r[1] and r[1] < 0)
    print(f"    frame  #0        {dict(fs)}")
    print(f"    frame  negative  {dict(fl)}")

    if dump:
        print(f"\n  first {dump} sites:")
        for a, f, s, p in rows[:dump]:
            print(f"    {a:#08x}  frame {str(f):>6}  slot {str(s):>4}  pushed {p:>3}")
    return 0


if __name__ == "__main__":
    n = int(sys.argv[sys.argv.index("--dump") + 1]) if "--dump" in sys.argv else 0
    sys.exit(main(n))
