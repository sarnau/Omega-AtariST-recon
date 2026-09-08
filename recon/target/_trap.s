* _trap  text 0x44-0x54  (16 bytes)
    44: movel %sp@+,0x214
    4a: trap #1
    4c: movel 0x214,%sp@-
    52: rts
