/*
 * TDRAW.H - what tdraw.c defines for the other modules.
 */
#ifndef TDRAW_H
#define TDRAW_H

EXTERN VOID Tdrawp();			/* 0x17144 */
EXTERN VOID Tdraw();			/* 0x17208 -- paint resource image (grp, idx) at y, x */
EXTERN WORD pixfrac();			/* 0x17242 */

#endif
