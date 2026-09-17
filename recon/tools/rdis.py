#!/usr/bin/env python3
"""Turn a range of OMEGA.PRG's text into DRI assembly source.

    rdis.py LO HI OUT [ELO EHI [HEADER]]

For the hand-written assembly modules, which have no compiler in the loop and
so cannot be reconstructed from C.  The range is disassembled from its own
start -- a linear sweep from file offset 0 drifts -- converted from objdump's
MIT syntax to the DRI syntax as68 wants, given labels at every internal branch
target, and every long the loader relocates emitted as a symbol so the object
still relocates and the comparison skips those words.

The optional ELO/EHI pair marks a region to carry verbatim as .dc.b, for code
that differs from its deobfuscated form and that nothing assembles to; any
relocated longs inside it are still emitted as symbols.  HEADER names a file
whose contents become the comment at the top of the output.
"""
import pathlib, re, struct, subprocess, tempfile

import sys
# rdis.py LO HI OUT [ELO EHI] -- the optional pair is a region carried verbatim
LO, HI = int(sys.argv[1], 0), int(sys.argv[2], 0)
OUT = sys.argv[3]
ELO, EHI = (int(sys.argv[4], 0), int(sys.argv[5], 0)) if len(sys.argv) > 5 else (HI, HI)
HDRFILE = sys.argv[6] if len(sys.argv) > 6 else None
PRG = "/Users/sarnau/GitHub/Omega-Origin-Systems/Omega Game Code/OMEGA.PRG"

def load():
    d = pathlib.Path(PRG).read_bytes()
    tl, dl, bl, syl = struct.unpack(">IIII", d[2:18])
    text = d[28:28+tl]
    fix, off = set(), 28+tl+dl+syl
    first, = struct.unpack(">I", d[off:off+4])
    pos, i = first, off+4; fix.add(pos)
    while i < len(d):
        b = d[i]; i += 1
        if b == 0: break
        if b == 1: pos += 254; continue
        pos += b; fix.add(pos)
    return text, tl, fix

def dis(text, lo, hi):
    with tempfile.NamedTemporaryFile(suffix=".bin", delete=False) as f:
        f.write(text[lo:hi]); p = f.name
    r = subprocess.run(["m68k-elf-objdump","-D","-b","binary","-m","m68k:68000",
                        f"--adjust-vma={lo:#x}", p], capture_output=True, text=True)
    out = []
    for l in r.stdout.splitlines():
        if "\t" not in l or not re.match(r"\s*[0-9a-f]+:", l): continue
        q = l.split("\t")
        txt = q[-1].strip()
        if re.fullmatch(r"[0-9a-f ]+", txt):        # continuation of the line above
            out[-1] = (out[-1][0], out[-1][1] + q[1].strip().replace(" ",""), out[-1][2])
            continue
        out.append((int(q[0].split(":")[0].strip(),16), q[1].strip().replace(" ",""), txt))
    return out

SUF = {"b":".b","w":".w","l":".l"}
NOSUF = {"rts","trap","lea","dbf","moveq","btst","bclr","bset","nop","swap","rte"}
RENAME = {"linkw": "link", "linkl": "link"}
BR = {"bra","bsr","beq","bne","blt","ble","bgt","bge","bhi","bls","bcc","bcs","bmi","bpl"}

def mnem(h):
    if h in RENAME: return RENAME[h]
    if h in NOSUF or h in ("unlk","link"): return h
    m = re.fullmatch(r"(b(?:ra|sr|eq|ne|lt|le|gt|ge|hi|ls|cc|cs|mi|pl))([sw])", h)
    if m: return f"{m.group(1)}.{'s' if m.group(2)=='s' else 'w'}"
    m = re.fullmatch(r"(move[am]?|clr|cmp[i]?|add[qai]?|sub[qai]?|and[i]?|or[i]?|eor[i]?|"
                     r"ls[lr]|as[lr]|ro[lr]|not|neg|tst|ext|swap|btst|bclr|bset|movem|movep)([bwl])", h)
    if m: return f"{m.group(1)}{SUF[m.group(2)]}"
    return h

REG = {"%fp":"A6","%sp":"SP","%sr":"SR","%ccr":"CCR","%usp":"USP"}
def rname(r): return REG.get(r, r[1:].upper())

def disp(v):
    """The displacement of an *indexed* d(An,Xn) operand.  objdump prints that
    one in hex with no prefix, but prints a plain d(An) displacement and a #
    immediate in decimal -- so only this form goes through here."""
    neg = v.startswith("-")
    n = int(v.lstrip("-"), 16)
    return ("0" if n == 0 else f"${n:x}") if not neg else f"-${n:x}"


def num(v):
    if v in ("0", "0x0"): return "0"
    n = int(v,16) if v.startswith("0x") else int(v,16) if re.fullmatch(r"-?[0-9a-f]+",v) and not v.lstrip("-").isdigit() else int(v)
    return f"${n:x}" if n >= 0 else f"-${-n:x}"

def opnd(o, syms, lab):
    o = o.strip()
    if "/" in o or re.fullmatch(r"%[ad]\d-%[ad]\d", o):
        parts = []
        for q in o.split("/"):
            m = re.fullmatch(r"%([ad])(\d)-%([ad])(\d)", q)
            if m:
                parts.append(f"{m.group(1).upper()}{m.group(2)}-{m.group(3).upper()}{m.group(4)}")
            elif re.fullmatch(r"%[ad]\d", q):
                parts.append(rname(q))
            else:
                parts = None; break
        if parts:
            return "/".join(parts)
    m = re.fullmatch(r"(%\w+)@\((-?\w+),(%\w+):([wl])\)", o)
    if m: return f"{disp(m.group(2))}({rname(m.group(1))},{rname(m.group(3))}.{m.group(4).upper()})"
    m = re.fullmatch(r"(%\w+)@\((-?\w+)\)", o)
    if m: return f"{num(m.group(2))}({rname(m.group(1))})"
    m = re.fullmatch(r"(%\w+)@\+", o)
    if m: return f"({rname(m.group(1))})+"
    m = re.fullmatch(r"(%\w+)@-", o)
    if m: return f"-({rname(m.group(1))})"
    m = re.fullmatch(r"(%\w+)@", o)
    if m: return f"({rname(m.group(1))})"
    m = re.fullmatch(r"(%\w+)-(%\w+)", o)
    if m: return f"{rname(m.group(1))}-{rname(m.group(2))}"
    if re.fullmatch(r"%\w+", o): return rname(o)
    m = re.fullmatch(r"#(-?(?:0x)?[0-9a-f]+)", o)
    if m: return "#" + num(m.group(1))
    m = re.fullmatch(r"(?:0x)?([0-9a-f]+)", o)
    if m:
        v = int(m.group(1),16)
        if v in lab: return f"L{v:05x}"
        if v in syms: return syms[v]
        return f"${v:x}"
    return o

def main():
    text, tl, fix = load()
    ins = dis(text, LO, ELO) + dis(text, EHI, HI)
    syms = {}
    for a in range(LO, HI, 2):
        if a in fix:
            v, = struct.unpack(">I", text[a:a+4])
            syms.setdefault(v, f"Lg{v:05x}")
    lab = set()
    for a, raw, t in ins:
        h = t.split()[0]
        if h[0] == "b" or h == "dbf":
            m = re.search(r"0x([0-9a-f]+)$", t)
            if m and LO <= int(m.group(1),16) < HI: lab.add(int(m.group(1),16))
    body = []
    def emit_ins(a, raw, t):
        if a in lab: body.append(f"L{a:05x}:")
        h, _, rest = t.partition(" ")
        mn = mnem(h)
        ops = [opnd(o, syms, lab) for o in re.split(r",(?![^(]*\))", rest) if o.strip()]
        # a byte-sized immediate is encoded in the low half of a word, so a
        # negative one has to be written unsigned or as68 sign-extends it
        if mn.endswith(".b"):
            ops = [("#$%02x" % ((-int(o[2:].replace("$",""),16)) & 0xff)
                    if o.startswith("#-") else o) for o in ops]
        body.append(f"\t{mn:<8}{','.join(ops)}")
    i = 0
    for a, raw, t in ins:
        if a == EHI:
            body.append("")
            body.append("* --- obfuscated region, carried as bytes: see the header ---")
            p = ELO
            while p < EHI:
                if p in fix:
                    v, = struct.unpack(">I", text[p:p+4])
                    body.append(f"\t.dc.l\t{syms[v]}")
                    p += 4
                else:
                    run = []
                    while p < EHI and p not in fix and len(run) < 8:
                        run.append(text[p]); p += 1
                    body.append("\t.dc.b\t" + ",".join(f"${b:02x}" for b in run))
            body.append("* --- end of the obfuscated region ---")
            body.append("")
        emit_ins(a, raw, t)
    head = ["\t.globl\t" + s for s in sorted(syms.values())]
    pathlib.Path(OUT).write_text(HEADER + "\n".join(head) + "\n\n" + "\n".join(body) + "\n")
    print(f"  wrote {OUT}: {len(ins)} instructions, {len(lab)} labels, {len(syms)} symbols")

HEADER = pathlib.Path(HDRFILE).read_text() if HDRFILE else "*\n"

main()
