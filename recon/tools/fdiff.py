#!/usr/bin/env python3
"""Side-by-side compare of a rebuilt object's functions against ground truth.

usage: fdiff.py <object.o> <target-dir> [function ...]
"""
import json, os, re, struct, subprocess, sys

LABEL = re.compile(r'L\d+$')


def objsyms(path):
    o = open(path, 'rb').read()
    _, tl, dl, bl, syl = struct.unpack('>HIIII', o[:18])
    off = 28 + tl + dl
    fns = []
    for i in range(off, off + syl, 14):
        e = o[i:i + 14]
        n = e[:8].rstrip(b'\x00').decode('latin1')
        t, v = struct.unpack('>H', e[8:10])[0], struct.unpack('>I', e[10:14])[0]
        if (t & 0x0200) and not n.startswith('~') and not LABEL.fullmatch(n):
            fns.append((v, n))
    fns.sort()
    return o[28:28 + tl], [(n, v, (fns[i + 1][0] if i + 1 < len(fns) else tl))
                           for i, (v, n) in enumerate(fns)]


def disasm(binpath, start, end):
    r = subprocess.run(['m68k-elf-objdump', '-D', '-b', 'binary', '-m', 'm68k:68000',
                        f'--start-address={start}', f'--stop-address={end}', binpath],
                       capture_output=True, text=True)
    out = []
    for l in r.stdout.splitlines():
        m = re.match(r'^\s*([0-9a-f]+):\t[0-9a-f ]+?\s*\t(.*)$', l)
        if m:
            out.append(m.group(2).strip())
    return out


def norm(s):
    """Drop absolute addresses so only the instruction shape is compared."""
    s = re.sub(r'0x[0-9a-f]+', 'A', s)
    return re.sub(r'\s+', ' ', s).strip()


def main(obj, tdir, only):
    text, fns = objsyms(obj)
    tmp = '/tmp/_fdiff_text.bin'
    open(tmp, 'wb').write(text)
    manifest = json.load(open(os.path.join(tdir, 'manifest.json')))
    tgt = {f['name']: f for f in manifest['functions']}
    rc = 0
    for name, start, end in fns:
        if only and name not in only:
            continue
        t = tgt.get(name)
        if not t:
            print(f'{name}: not in target'); rc = 1; continue
        mine = disasm(tmp, start, end)
        theirs = [l.split(': ', 1)[1] for l in
                  open(os.path.join(tdir, name + '.s')).read().splitlines()[1:] if ': ' in l]
        same = [norm(a) for a in mine] == [norm(b) for b in theirs]
        print(f"\n=== {name}  target {t['size']}B / mine {end-start}B  "
              f"{'MATCH' if same else 'DIFFERS'} ===")
        if same:
            continue
        rc = 1
        w = max((len(x) for x in theirs), default=0) + 2
        for i in range(max(len(mine), len(theirs))):
            a = theirs[i] if i < len(theirs) else ''
            b = mine[i] if i < len(mine) else ''
            mark = '  ' if norm(a) == norm(b) else '->'
            print(f'  {mark} {a:<{w}} | {b}')
    return rc


if __name__ == '__main__':
    sys.exit(main(sys.argv[1], sys.argv[2], set(sys.argv[3:])))
