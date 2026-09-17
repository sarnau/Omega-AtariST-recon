/*
 * PARSE.H - what parse.c defines for the other modules.
 */
#ifndef PARSE_H
#define PARSE_H

EXTERN BYTE *skipto();			/* 0x2fe42 */
EXTERN BYTE *skipover();		/* 0x2fe78 */
EXTERN WORD prefixmatch();		/* 0x2feae */
EXTERN VOID conopen();			/* 0x2fefe */
EXTERN VOID conclose();			/* 0x2ff06 */
EXTERN WORD conin();			/* 0x2ff0e */
EXTERN WORD conwait();			/* 0x2ff4a */
EXTERN WORD conwtim();			/* 0x2ff64 */
EXTERN WORD kbhit();			/* 0x2ff9a */
EXTERN VOID conout();			/* 0x30006 */
EXTERN VOID conflush();			/* 0x30022 */
EXTERN VOID conrs();			/* 0x3002a */
EXTERN VOID tick();			/* 0x3008a */
EXTERN VOID sputc();			/* 0x300cc */
EXTERN BYTE _ungot;			/* 0x36396 */
EXTERN WORD _ungotc;			/* 0x38eac */
EXTERN BYTE *_sbufp;			/* 0x38eae */

#endif
