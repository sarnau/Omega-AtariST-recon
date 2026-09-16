/*
 * TEBLOCK.H - what teblock.c defines for the other modules.
 */
#ifndef TEBLOCK_H
#define TEBLOCK_H

EXTERN VOID drwblk();			/* 0x02454 -- draw the current terrain block */
EXTERN VOID teblkpl();			/* 0x025d8 -- Block Plop */
EXTERN VOID tepaint();			/* 0x02704 -- /tepalpk.c: paint a tile at (r, c) */
EXTERN VOID telabls();			/* 0x02816 -- PROVISIONAL (terscr.c) */
EXTERN VOID tecell();			/* 0x02862 -- PROVISIONAL (terscr.c) */
EXTERN VOID temapsc();			/* 0x028f8 -- /tepalpk.c: scroll the map */
EXTERN BYTE telmx[];			/* 0x30d82 */
EXTERN BYTE telmy[];			/* 0x30d88 */
EXTERN BYTE telmap[];			/* 0x30d8e */
EXTERN BYTE teltile[];			/* 0x30d94 */
EXTERN BYTE telblk[];			/* 0x30d9a */

#endif
