/*
 * TXTPRNT.H - what txtprnt.c defines for the other modules.
 */
#ifndef TXTPRNT_H
#define TXTPRNT_H

/*
 * txtcolr()'s three codes; anything else is an INK() colour.
 */
#define TX_NORMAL	-1
#define TX_INVERSE	-2
#define TX_GREY		-3

EXTERN VOID txtcolr();			/* 0x15a40 -- pick the text colour */
EXTERN VOID txtpos();			/* 0x15ab2 -- set the text cursor */
EXTERN VOID fmtrow();			/* 0x15ad8 */
EXTERN VOID fmtcol();			/* 0x15afc */
EXTERN VOID fmtclr();			/* 0x15b20 */
EXTERN VOID txtputc();			/* 0x15b34 */
EXTERN VOID txtprnt();			/* 0x15b70 -- format to the screen */

#endif
