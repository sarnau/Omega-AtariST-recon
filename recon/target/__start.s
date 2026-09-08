* __start  text 0x0-0x44  (68 bytes)
     0: moveal %sp@(4),%a0
     4: movel %a0,0x218
     a: moveal %a0@(24),%a1
     e: movel %a0@(28),%d0
    12: asrl #1,%d0
    14: beqw 0x20
    18: subql #1,%d0
    1a: clrw %a1@+
    1c: dbf %d0,0x1a
    20: movel %a1,0x21c
    26: lea %a0@(128),%a2
    2a: moveb %a2@+,%d0
    2c: andiw #255,%d0
    30: movew %d0,%sp@-
    32: movel %a2,%sp@-
    34: subal %fp,%fp
    36: jsr 0x82
    3c: moveq #0,%d0
    3e: trap #2
    40: unlk %fp
    42: rts
