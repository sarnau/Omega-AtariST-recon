/*
 * FSPANE.H - what fspane.c defines for the other modules.
 */
#ifndef FSPANE_H
#define FSPANE_H

EXTERN VOID fsreset();			/* 0x1460c */
EXTERN VOID fsbutn();			/* 0x14760 */
EXTERN VOID fspick();			/* 0x14786 -- select line n */
EXTERN VOID fsopen();			/* 0x147f0 -- open the selected line */

#endif
