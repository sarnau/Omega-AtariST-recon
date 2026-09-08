#!/usr/bin/env python3
"""Extract ground truth from an unstripped GEMDOS PRG.

Parses the DRI symbol table, derives exact function boundaries from the text
symbols, and writes one disassembly file per function plus a manifest.
"""
import json, os, re, struct, subprocess, sys

SYM_DEFINED, SYM_GLOBAL = 0x8000, 0x2000
SEG_DATA, SEG_TEXT, SEG_BSS = 0x0400, 0x0200, 0x0100


def parse(path):
    d = open(path, 'rb').read()
    magic, tl, dl, bl, syl = struct.unpack('>HIIII', d[:18])
    if magic != 0x601A:
        sys.exit(f'{path}: not a GEMDOS PRG (magic {magic:#06x})')
    off = 28 + tl + dl
    syms = []
    for i in range(off, off + syl, 14):
        e = d[i:i + 14]
        name = e[:8].rstrip(b'\x00').decode('latin1')
        typ, val = struct.unpack('>H', e[8:10])[0], struct.unpack('>I', e[10:14])[0]
        syms.append({'name': name, 'type': typ, 'value': val,
                     'seg': 'text' if typ & SEG_TEXT else
                            'data' if typ & SEG_DATA else
                            'bss' if typ & SEG_BSS else '?',
                     'local': name.startswith('~')})
    return {'data': d, 'text_len': tl, 'data_len': dl, 'bss_len': bl,
            'sym_len': syl, 'reloc_off': off + syl, 'syms': syms}


def boundaries(p):
    """Global text symbols, sorted, give [start, end) for each function."""
    g = sorted({(s['value'], s['name']) for s in p['syms']
                if s['seg'] == 'text' and not s['local']})
    out = []
    for i, (addr, name) in enumerate(g):
        end = g[i + 1][0] if i + 1 < len(g) else p['text_len']
        out.append({'name': name, 'start': addr, 'end': end, 'size': end - addr})
    return out


def disasm(text_bin, start, end):
    r = subprocess.run(
        ['m68k-elf-objdump', '-D', '-b', 'binary', '-m', 'm68k:68000',
         f'--start-address={start}', f'--stop-address={end}', text_bin],
        capture_output=True, text=True)
    lines = []
    for l in r.stdout.splitlines():
        m = re.match(r'^\s*([0-9a-f]+):\t([0-9a-f ]+?)\s*\t(.*)$', l)
        if m:
            lines.append(f'{int(m.group(1),16):6x}: {m.group(3)}')
    return '\n'.join(lines)


def main(prg, outdir):
    p = parse(prg)
    os.makedirs(outdir, exist_ok=True)
    text_bin = os.path.join(outdir, '_text.bin')
    open(text_bin, 'wb').write(p['data'][28:28 + p['text_len']])
    open(os.path.join(outdir, '_data.bin'), 'wb').write(
        p['data'][28 + p['text_len']:28 + p['text_len'] + p['data_len']])

    funcs = boundaries(p)
    for f in funcs:
        body = disasm(text_bin, f['start'], f['end'])
        with open(os.path.join(outdir, f"{f['name'].lstrip('_')}.s"), 'w') as fh:
            fh.write(f"* {f['name']}  text {f['start']:#x}-{f['end']:#x}"
                     f"  ({f['size']} bytes)\n{body}\n")

    manifest = {
        'source': os.path.basename(prg),
        'sizes': {k: p[k] for k in ('text_len', 'data_len', 'bss_len', 'sym_len')},
        'reloc_len': len(p['data']) - p['reloc_off'],
        'total': len(p['data']),
        'functions': funcs,
        'symbols': [{k: s[k] for k in ('name', 'type', 'value', 'seg', 'local')}
                    for s in p['syms']],
    }
    with open(os.path.join(outdir, 'manifest.json'), 'w') as fh:
        json.dump(manifest, fh, indent=2)

    print(f"{prg}: {len(p['data'])} bytes total")
    for k in ('text_len', 'data_len', 'bss_len', 'sym_len'):
        print(f"  {k:9s} {p[k]:#7x}")
    print(f"  reloc     {manifest['reloc_len']:#7x}")
    print(f"\n{len(funcs)} functions, {len(p['syms'])} symbols "
          f"({sum(s['local'] for s in p['syms'])} local)")
    for f in funcs:
        print(f"  {f['start']:#06x}-{f['end']:#06x}  {f['size']:4d}  {f['name']}")


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
