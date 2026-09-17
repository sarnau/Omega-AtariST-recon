/*
 * AUTHSCR.H - what authscr.c defines for the other modules.
 */
#ifndef AUTHSCR_H
#define AUTHSCR_H

/*
 * The authorization screen's two buttons, counted from 0.
 */
#define AU_ECM		3	/* ECM, or Continue after an error */
#define AU_DESIGN	4	/* Design, or Cancel */

EXTERN VOID authmnu();			/* 0x00074 */
EXTERN WORD authvfy();			/* 0x0010c */
EXTERN WORD authscr();			/* 0x005fe */
EXTERN WORD vrfyscr();			/* 0x0061a */
EXTERN BYTE crdchk();			/* 0x00630 */
EXTERN BYTE prsok;			/* 0x36488 -- COINED */
EXTERN BYTE pcontfl;			/* 0x3648a -- name */
EXTERN BYTE prswarn;			/* 0x3648c -- COINED */
EXTERN BYTE *prsline;			/* 0x3648e -- COINED */

#endif
