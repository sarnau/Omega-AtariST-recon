/*
 * GFXASM.H - what gfxasm.s defines for the other modules.
 */
#ifndef GFXASM_H
#define GFXASM_H

EXTERN BYTE blthit();			/* 0x2a892 */
EXTERN VOID bltcopy();			/* 0x2a89a */
EXTERN VOID bltmask();			/* 0x2a8a2 */
EXTERN UWORD dblbits();			/* 0x2a8aa */
EXTERN VOID blt_mask();			/* 0x2aa34 */
EXTERN VOID blt_copy();			/* 0x2aa9e */
EXTERN VOID boxfill();			/* 0x2aafc -- one plane, read and write */
EXTERN VOID sndwreg();			/* 0x2ab5c -- the supervisor-mode YM write, 0x2ab5c */
EXTERN VOID dissolv();			/* 0x2ab74 */
EXTERN VOID unhuff();			/* 0x2ac0a */
EXTERN BYTE *unrle();			/* 0x2ac86 */
EXTERN VOID toplane();			/* 0x2acca */

#endif
