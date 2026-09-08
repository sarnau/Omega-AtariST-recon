* _trap13  text 0x54-0x64  (16 bytes)
    54: movel %sp@+,0x214
    5a: trap #13
    5c: movel 0x214,%sp@-
    62: rts
