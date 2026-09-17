#!/usr/bin/env python3
"""synmap.py -- name every entry of optab (0x32d2a) from NEW_SYN.DAT.

NEW_SYN.DAT is 109 big-endian WORD offsets followed by one run of cmdtab
indices per opcode, in opcode order; rendering run i against cmdtab
(0x35a3c, 171 string pointers) gives the source line the AI editor shows
for optab[i].  0xFB introduces a phrase, 0xFE closes a run.
"""
import pathlib, struct
PRG = "/Users/sarnau/GitHub/Omega-Origin-Systems/Omega Game Code/OMEGA.PRG"
SYN = "/Users/sarnau/GitHub/Omega-Origin-Systems/OMEGA/OMEGA.DSK/NEW_SYN.DAT"
d = pathlib.Path(PRG).read_bytes()
tl, dl = struct.unpack(">II", d[2:10]); img = d[28:28+tl+dl]
s = lambda a: img[a:img.index(b'\0', a)].decode('latin1')
cmd = [s(struct.unpack(">I", img[i:i+4])[0]) for i in range(0x35a3c, 0x35ce8, 4)]
tab = [struct.unpack(">I", img[0x32d2a+4*i:0x32d2e+4*i])[0] for i in range(108)]
syn = pathlib.Path(SYN).read_bytes()
off = [struct.unpack(">H", syn[i:i+2])[0] for i in range(0, 218, 2)]
for i in range(108):
    run = syn[218+off[i]:218+off[i+1]]
    w = ['<FB>' if b == 0xFB else '<END>' if b == 0xFE
         else cmd[b] if b < len(cmd) else '?%02x' % b for b in run]
    print("%3d  %06x  %s" % (i, tab[i], ' '.join(w)))
