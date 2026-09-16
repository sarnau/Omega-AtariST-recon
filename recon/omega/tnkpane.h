/*
 * TNKPANE.H - what tnkpane.c defines for the other modules.
 */
#ifndef TNKPANE_H
#define TNKPANE_H

EXTERN VOID tnkpane();			/* 0x14cc4 -- the scrolling list pane */
EXTERN WORD fsenter();			/* 0x14e22 */
EXTERN VOID fsgetnm();			/* 0x14e8a */
EXTERN VOID fsext();			/* 0x14f0c -- set the list pane's filter */
EXTERN VOID setdirs();			/* 0x14f3e */
EXTERN VOID edcurs();			/* 0x14f4e */

#endif
