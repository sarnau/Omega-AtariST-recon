#!/usr/bin/env python3
"""Disassemble one corpus function pair: shipped member against ours.

    dis1.py <member.o> [--ours-only|--theirs-only]
"""
import pathlib, shutil, struct, subprocess, sys, tempfile
sys.path.insert(0, str(pathlib.Path(__file__).parent))
from corpus import ALCYON, BIN, KIT, SRC, ARCHIVES, text_of, members, build


def dis(text, title):
    with tempfile.NamedTemporaryFile(suffix=".bin", delete=False) as f:
        f.write(text); path = f.name
    r = subprocess.run(["m68k-elf-objdump", "-D", "-b", "binary",
                        "-m", "m68k:68000", path], capture_output=True, text=True)
    print(f"===== {title} ({len(text)} bytes)")
    print("\n".join(r.stdout.splitlines()[6:]))


def main(member, which):
    work = pathlib.Path(tempfile.mkdtemp(prefix="dis1-"))
    ref = work / "ref"; ref.mkdir()
    mine = work / "mine"; mine.mkdir()
    try:
        for arc in ARCHIVES:
            a = KIT / arc
            if not a.exists():
                continue
            shutil.copy(a, ref / arc)
            if member not in members(ref / arc, ref):
                continue
            subprocess.run([str(BIN / "ar68"), "x", arc, member],
                           cwd=ref, capture_output=True)
            if which != "ours":
                dis(text_of(ref / member), f"shipped {arc}({member})")
            if which != "theirs":
                csrc = SRC / "libsrc" / (member[:-2] + ".c")
                obj = build(csrc, mine)
                dis(text_of(obj), f"ours {member}")
                print(f"===== our assembly")
                print((mine / (csrc.stem + ".s")).read_text())
            return 0
        print(f"{member}: not in any archive")
        return 1
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    w = "ours" if "--ours-only" in sys.argv else "theirs" if "--theirs-only" in sys.argv else "both"
    sys.exit(main(sys.argv[1], w))
