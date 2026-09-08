* _trap14  text 0x64-0x74  (16 bytes)
    64: movel %sp@+,0x214
    6a: trap #14
    6c: movel 0x214,%sp@-
    72: rts
