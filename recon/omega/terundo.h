/*
 * TERUNDO.H - what terundo.c defines for the other modules.
 */
#ifndef TERUNDO_H
#define TERUNDO_H

EXTERN VOID teundmn();			/* 0x03224 */
EXTERN WORD teumark();			/* 0x034b6 */
EXTERN VOID tereset();			/* 0x034d4 -- PROVISIONAL (terscr.c) */
EXTERN VOID teupos();			/* 0x03512 */
EXTERN VOID teuprep();			/* 0x035a0 -- record the mode, snapshot the map */
EXTERN BYTE teundo();			/* 0x0360c -- Edit > Undo/Redo */

#endif
