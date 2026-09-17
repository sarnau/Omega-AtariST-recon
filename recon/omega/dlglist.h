/*
 * DLGLIST.H - what dlglist.c defines for the other modules.
 */
#ifndef DLGLIST_H
#define DLGLIST_H

EXTERN WORD txtitem();			/* 0x0d046 */
EXTERN WORD kbditem();			/* 0x0d0f2 */
EXTERN VOID dlginit();			/* 0x0d168 */
EXTERN VOID dlgterm();			/* 0x0d186 */
EXTERN VOID dlgstart();			/* 0x0d18e */
EXTERN VOID dlgnew();			/* 0x0d1c2 -- start a fresh item list */
EXTERN VOID dlgadd();			/* 0x0d1ea -- "To many dialog items" */
EXTERN VOID dlgdraw();			/* 0x0d4b4 -- draw every item once */
EXTERN WORD dlgrun();			/* 0x0d530 -- one pass of the dialog loop */

#endif
