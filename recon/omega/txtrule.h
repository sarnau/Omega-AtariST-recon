/*
 * TXTRULE.H - what txtrule.c defines for the other modules.
 */
#ifndef TXTRULE_H
#define TXTRULE_H

EXTERN VOID txtrule();			/* 0x03c56 -- a rule across it */
EXTERN VOID txtseg();			/* 0x03cf8 -- PROVISIONAL, draw n chars at the pen */
EXTERN VOID txtpchk();			/* 0x03d6a -- PROVISIONAL, page-break check */
EXTERN VOID txtnl();			/* 0x03da4 -- PROVISIONAL, newline/scroll */
EXTERN WORD txtclip();			/* 0x03f1c -- PROVISIONAL, fit a run to the line */
EXTERN LONG lmin();			/* 0x03ffc */
EXTERN LONG lmax();			/* 0x04024 */
EXTERN BYTE *lalloc();			/* 0x0404c */
EXTERN VOID grpsetup();			/* 0x040ae */

#endif
