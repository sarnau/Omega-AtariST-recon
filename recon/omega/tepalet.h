/*
 * TEPALET.H - what tepalet.c defines for the other modules.
 */
#ifndef TEPALET_H
#define TEPALET_H

EXTERN VOID tepalet();			/* 0x02c32 -- terscr.c's PROVISIONAL name */
EXTERN VOID tepalsc();			/* 0x02d22 -- scroll the palette */
EXTERN VOID temkext();			/* 0x02e12 */
EXTERN VOID tecpblk();			/* 0x02f38 -- copy the marked squares into the block */
EXTERN VOID temark();			/* 0x030d6 -- toggle the mark under a point */

#endif
