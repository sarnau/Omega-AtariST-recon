/*
 * SHWCODE.H - what shwcode.c defines for the other modules.
 */
#ifndef SHWCODE_H
#define SHWCODE_H

/*
 * A register page's item list, varlist[page]: register numbers, one row
 * each, and these special rows.  The three states print as NA or DN/UP,
 * NO/YES.
 */
#define VL_END		(-1)	/* the end of the list */
#define VL_GAP		(-2)	/* an empty row */
#define VL_SHLD		(-3)	/* the Shield state */
#define VL_LOCK		(-4)	/* the Scanner Lock state */
#define VL_LSTN		(-5)	/* the Listener: is any tank locked on? */
#define VL_NAME		(-6)	/* the tank's name */
#define VL_PROC		(-7)	/* the program variable its pc is in */

EXTERN WORD pcvar();			/* 0x0ade6 -- the variable a code offset lies in */
EXTERN VOID shwvar();			/* 0x0ae52 */
EXTERN VOID shwcode();			/* 0x0af0e -- show the p-code line at a pc */
EXTERN VOID varlbls();			/* 0x0b1d0 */
EXTERN BYTE lbldash[];			/* 0x31a5e */
EXTERN BYTE **lbllist[];		/* 0x31a70 */
EXTERN BYTE lbldist[];			/* 0x31a90 */
EXTERN BYTE *varlist[];			/* 0x31a9a -- one item list per display mode */
EXTERN BYTE lblxloc[];			/* 0x31aba */
EXTERN BYTE lblyloc[];			/* 0x31ac6 */
EXTERN BYTE lbldir[];			/* 0x31ad2 */
EXTERN BYTE relword[];			/* 0x31adc -- comparison code -> its word */
EXTERN BYTE *lblpg0[];			/* 0x31ae2 */
EXTERN BYTE *lblpg1[];			/* 0x31af2 */
EXTERN BYTE *lblpg2[];			/* 0x31b42 */
EXTERN BYTE *lblpg3[];			/* 0x31b92 */
EXTERN BYTE *lblpg4[];			/* 0x31bda */
EXTERN BYTE *lblpg5[];			/* 0x31c1e */
EXTERN BYTE varpg0[];			/* 0x31c2a */
EXTERN BYTE varpg1[];			/* 0x31c2e */
EXTERN BYTE varpg2[];			/* 0x31c42 */
EXTERN BYTE varpg3[];			/* 0x31c56 */
EXTERN BYTE varpg4[];			/* 0x31c68 */
EXTERN BYTE varpg5[];			/* 0x31c7a */
EXTERN BYTE varpg6[];			/* 0x31c8c */
EXTERN BYTE lblreg1[];			/* 0x31c8e */
EXTERN BYTE varpg7[];			/* 0x31ca0 */
EXTERN BYTE lblreg2[];			/* 0x31ca2 */

#endif
