/*
 * BUTINIT.H - what butinit.c defines for the other modules.
 */
#ifndef BUTINIT_H
#define BUTINIT_H

EXTERN BOOLEAN rdbut();			/* 0x1c9f6 */
EXTERN VOID ButInit();			/* 0x1ca24 */
EXTERN VOID butclr();			/* 0x1caa2 -- clear butword and butmode */
EXTERN BYTE butnum[16];			/* 0x32ffa -- the operand's digit text */
EXTERN UWORD butword;			/* 0x36f22 -- the instruction being built */
EXTERN BYTE *synend;			/* 0x36f24 -- one past the syntax table */
EXTERN WORD butmode;			/* 0x36f28 -- butword & 3, the operand tag */

#endif
