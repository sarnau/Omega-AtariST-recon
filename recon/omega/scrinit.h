/*
 * SCRINIT.H - what scrinit.c defines for the other modules.
 */
#ifndef SCRINIT_H
#define SCRINIT_H

EXTERN VOID scrinit();			/* 0x28de0 */
EXTERN BYTE scrgem;			/* 0x34abe -- - TRUE while the desktop is up */
EXTERN WORD lastclr;			/* 0x34ac0 */
EXTERN BYTE fontdat[2048];		/* 0x34ac2 -- 128 chars of 16 bytes */
EXTERN WORD scrpal[16];			/* 0x352c2 -- the sixteen swapped colours */
EXTERN BYTE fontext;			/* 0x352e2 -- the upper 32 were read */
EXTERN WORD fllmask[16];		/* 0x352e4 */
EXTERN WORD flrmask[16];		/* 0x35304 */
EXTERN BYTE scrshow;			/* 0x36fbc -- which screen is the back buffer */
EXTERN UWORD mask0;			/* 0x36fbe */
EXTERN UWORD mask1;			/* 0x36fc0 */
EXTERN BYTE mask2;			/* 0x36fc2 */
EXTERN BYTE mask3;			/* 0x36fc4 */
EXTERN WORD curplan;			/* 0x36fe6 */
EXTERN UWORD xorv0;			/* 0x36fe8 */
EXTERN UWORD xorv1;			/* 0x36fea */
EXTERN BYTE xorv2;			/* 0x36fec */
EXTERN BYTE xorv3;			/* 0x36fee */
EXTERN WORD scrrez;			/* 0x36ff0 -- Getrez() from the setup */
EXTERN WORD stpal[16];			/* 0x36ff2 -- the sixteen hardware words */

#endif
