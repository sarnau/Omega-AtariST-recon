/*
 * STDLIB.H - the arithmetic and allocation helpers OMEGA.PRG links.
 *
 * min, max and abs are functions here (minmax.c), not the Developer's Kit's
 * macros; alloc is gemdos.c's bump allocator.
 */
#ifndef STDLIB_H
#define STDLIB_H

EXTERN WORD abs();			/* 0x3080a -- minmax.c */
EXTERN WORD max();			/* 0x30824 -- minmax.c */
EXTERN WORD min();			/* 0x30840 -- minmax.c */
EXTERN WORD atoi();			/* 0x2fc16 -- string.c */
EXTERN BYTE *alloc();			/* 0x2f940 -- gemdos.c: bump allocation, 0 if full */

#endif
