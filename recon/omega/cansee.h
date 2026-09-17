/*
 * CANSEE.H - what cansee.c defines for the other modules.
 */
#ifndef CANSEE_H
#define CANSEE_H

EXTERN VOID fldclip();			/* 0x18986 -- clamp a square to the board */
EXTERN VOID stepto();			/* 0x189da -- one square toward a square */
EXTERN VOID stpline();			/* 0x18a36 -- one square along a line */
EXTERN BOOLEAN cansee();		/* 0x18b90 -- clear sight line, square to square */
EXTERN WORD tnkhere();			/* 0x18c3a -- the live tank on a square, or -1 */
EXTERN WORD calcdir();			/* 0x18ca6 -- compass direction, square to square */

#endif
