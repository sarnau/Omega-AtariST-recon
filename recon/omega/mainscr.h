/*
 * MAINSCR.H - what mainscr.c defines for the other modules.
 */
#ifndef MAINSCR_H
#define MAINSCR_H

EXTERN WORD mainscr();			/* 0x1ddba */
EXTERN WORD prtnews();			/* 0x1e068 */
EXTERN WORD tnkfnd;			/* 0x36f2a -- the roster slot being loaded */
EXTERN LONG newstim;			/* 0x36f2c */
EXTERN LONG newsdly;			/* 0x36f30 */
EXTERN BYTE savclr;			/* 0x36f34 -- the clearance the file was saved at */

#endif
