* _putchar  text 0x200-0x214  (20 bytes)
   200: linkw %fp,#-4
   204: moveb %fp@(9),%d0
   208: extw %d0
   20a: movew %d0,%sp@
   20c: bsrs 0x1aa
   20e: unlk %fp
   210: rts
