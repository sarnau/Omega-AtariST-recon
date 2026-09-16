/*
 * RAND.H - what rand.c defines for the other modules.
 */
#ifndef RAND_H
#define RAND_H

EXTERN VOID bonk();			/* 0x1584a -- the refusal tone */
EXTERN WORD dirto();			/* 0x158ca -- the eight-way heading test */
EXTERN VOID rndinit();			/* 0x15956 */
EXTERN VOID rndterm();			/* 0x1596a */
EXTERN WORD rand();			/* 0x15972 -- 0..n-1, fldrnd.c */
EXTERN VOID clrscrn();			/* 0x159f4 */
EXTERN VOID txtfgbg();			/* 0x15a22 */
EXTERN BYTE txtgray;			/* 0x36cd4 */
EXTERN WORD txtclr;			/* 0x36cd6 */
EXTERN WORD txtx;			/* 0x36cd8 */
EXTERN WORD txty;			/* 0x36cda */

#endif
