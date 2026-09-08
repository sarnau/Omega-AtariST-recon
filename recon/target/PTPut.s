* _PTPut  text 0x1aa-0x1de  (52 bytes)
   1aa: linkw %fp,#-4
   1ae: cmpib #10,%fp@(9)
   1b4: bnes 0x1c6
   1b6: movew #13,%sp@
   1ba: movew #2,%sp@-
   1be: jsr 0x44
   1c4: addql #2,%sp
   1c6: moveb %fp@(9),%d0
   1ca: extw %d0
   1cc: movew %d0,%sp@
   1ce: movew #2,%sp@-
   1d2: jsr 0x44
   1d8: addql #2,%sp
   1da: unlk %fp
   1dc: rts
