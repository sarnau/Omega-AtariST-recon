/*
 * EDMARKS.H - what edmarks.c defines for the other modules.
 */
#ifndef EDMARKS_H
#define EDMARKS_H

EXTERN BOOLEAN ednextl();		/* 0x10d1e */
EXTERN BOOLEAN ednextp();		/* 0x10d72 */
EXTERN BYTE edbol();			/* 0x10daa */
EXTERN VOID edlnbeg();			/* 0x10e28 -- back to the start of the line */
EXTERN BOOLEAN edsrch();		/* 0x10e5c */
EXTERN BOOLEAN edsrchc();		/* 0x10ec6 */
EXTERN VOID edsetmk();			/* 0x10f62 -- save the point in marker n */
EXTERN VOID edmark();			/* 0x10fc6 -- restore the point from marker n */
EXTERN WORD edmkpos();			/* 0x1102c */
EXTERN VOID edmkswp();			/* 0x1107a */

#endif
