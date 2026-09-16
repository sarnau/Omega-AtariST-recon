/*
 * EDITSCR.H - what editscr.c defines for the other modules.
 */
#ifndef EDITSCR_H
#define EDITSCR_H

EXTERN WORD editscr();			/* 0x0fb94 */
EXTERN VOID edbinit();			/* 0x0fd58 */
EXTERN VOID edbhold();			/* 0x0fe3e */
EXTERN VOID edbdone();			/* 0x0feee */
EXTERN VOID winset();			/* 0x0fef6 -- "Invalid window %d"; -1 = off */
EXTERN BOOLEAN rdsrc();			/* 0x0ff9e */

#endif
