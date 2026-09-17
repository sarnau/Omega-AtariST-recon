#!/usr/bin/env python3
"""How much of the corpus shortfall is signed-versus-unsigned selection?

    signedscan.py

Several of the objects that do not match differ only in the choice between a
signed and an unsigned conditional branch, or between divs and divu.  That is
not a compiler defect: th-otto's libsrc has been modernised, and declares
size_t or unsigned where the sources the kit was built from used int.  Changing
strncat's size_t back to int makes it byte-identical.

This counts the objects whose every difference is one of those pairs, so the
corpus figure can be read as toolchain fidelity rather than source fidelity.
"""
import pathlib, shutil, struct, subprocess, sys, tempfile
sys.path.insert(0, str(pathlib.Path(__file__).parent))
from corpus import BIN, KIT, SRC, ARCHIVES, text_of, members, build

# signed conditional branch <-> its unsigned counterpart, by opcode high byte
PAIRS = {0x6E: 0x62, 0x62: 0x6E,        # bgt / bhi
         0x6F: 0x63, 0x63: 0x6F,        # ble / bls
         0x6C: 0x64, 0x64: 0x6C,        # bge / bcc
         0x6D: 0x65, 0x65: 0x6D}        # blt / bcs


def main():
    work = pathlib.Path(tempfile.mkdtemp())
    ref = work / "ref"; ref.mkdir(); mine = work / "mine"; mine.mkdir()
    exact = signed = other = 0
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
                th = text_of(ref / m)
                ob = build(csrc, mine)
                ou = text_of(ob) if ob else None
                if th is None or ou is None:
                    continue
                if len(th) != len(ou):
                    other += 1
                    continue
                diff = [i for i in range(len(th)) if th[i] != ou[i]]
                if not diff:
                    exact += 1
                elif all(PAIRS.get(th[i]) == ou[i] for i in diff):
                    signed += 1
                    rows.append((m, len(diff)))
                else:
                    other += 1
    finally:
        shutil.rmtree(work, ignore_errors=True)

    for m, n in sorted(rows):
        print(f"    {m:<14} {n} branch(es) differ, signed against unsigned")
    print(f"\n  {exact} byte-identical")
    print(f"  {signed} differ only in signed/unsigned branch selection")
    print(f"  {other} differ otherwise")
    print(f"\n  toolchain-attributable: {exact + signed} of "
          f"{exact + signed + other}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
