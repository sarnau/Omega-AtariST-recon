* _main  text 0xa6-0xea  (68 bytes)
    a6: linkw %fp,#0
    aa: pea 0x220
    b0: jsr 0x1de
    b6: addql #4,%sp
    b8: pea 0x90
    be: movew #38,%sp@-
    c2: jsr 0x64
    c8: addql #6,%sp
    ca: pea 0x22c
    d0: jsr 0x74
    d6: addl #256,%d0
    dc: movel %d0,%sp@-
    de: jsr 0xec
    e4: addql #8,%sp
    e6: unlk %fp
    e8: rts
