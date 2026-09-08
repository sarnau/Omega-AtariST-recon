* _puts  text 0x1de-0x200  (34 bytes)
   1de: linkw %fp,#-4
   1e2: bras 0x1f4
   1e4: moveal %fp@(8),%a0
   1e8: moveb %a0@,%d0
   1ea: extw %d0
   1ec: movew %d0,%sp@
   1ee: bsrs 0x1aa
   1f0: addql #1,%fp@(8)
   1f4: moveal %fp@(8),%a0
   1f8: tstb %a0@
   1fa: bnes 0x1e4
   1fc: unlk %fp
   1fe: rts
