* _doset  text 0x90-0xa6  (22 bytes)
    90: linkw %fp,#-4
    94: movel #1056,%fp@(-4)
    9c: moveal %fp@(-4),%a0
    a0: clrl %a0@
    a2: unlk %fp
    a4: rts
