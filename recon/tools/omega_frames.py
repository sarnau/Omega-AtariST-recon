#!/usr/bin/env python3
"""Test the argument-slot rule against OMEGA.PRG's 1037 frames.

    omega_frames.py

The rule derived from COMMAND.PRG's eight functions is that the (sp) argument
slot is only reserved when the frame has no locals, because otherwise the frame
bottom is a local.  OMEGA.PRG has no symbol table, but every function still
starts with `link a6,#-n`, and any use of the slot is a write to `%sp@`.  So the
rule can be checked on a sample 130 times larger: a frame with locals that also
writes to the slot would falsify it.
"""
import re, subprocess, sys

LINK = re.compile(r"^\s*([0-9a-f]+):\s+4e56\s+([0-9a-f]{4})\s+linkw")
SLOT = re.compile(r",%sp@$")
RTS = re.compile(r"\srts$")


def main():
    dis = subprocess.run(["m68k-elf-objdump", "-D", "-b", "binary",
                          "-m", "m68k:68000", "/tmp/omega_text.bin"],
                         capture_output=True, text=True).stdout.splitlines()
    frames = []            # (addr, displacement, index)
    for i, line in enumerate(dis):
        m = LINK.match(line)
        if m:
            d = int(m.group(2), 16)
            if d >= 0x8000:
                d -= 0x10000
            frames.append((int(m.group(1), 16), d, i))

    bad = withslot = nolocals = 0
    rows = []
    for k, (addr, disp, i) in enumerate(frames):
        end = frames[k + 1][2] if k + 1 < len(frames) else len(dis)
        uses = any(SLOT.search(l) for l in dis[i:end])
        locals_ = -disp - (4 if uses else 0)
        if uses:
            withslot += 1
            if disp != -4:                 # slot plus locals: rule says impossible
                bad += 1
                if len(rows) < 12:
                    rows.append(f"    {addr:#08x}  link #{disp}  writes (sp)")
        if disp == 0:
            nolocals += 1

    print(f"  {len(frames)} frames in OMEGA.PRG")
    print(f"    link #0                       {nolocals}")
    print(f"    link #-4                      {sum(1 for _, d, _ in frames if d == -4)}")
    print(f"    write to the (sp) slot        {withslot}")
    print(f"    ... of those, frame != -4     {bad}   <- would falsify the rule")
    for r in rows:
        print(r)
    return 0


if __name__ == "__main__":
    sys.exit(main())
