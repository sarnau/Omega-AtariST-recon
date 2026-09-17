/*
 * EDSEL.H - what edsel.c defines for the other modules.
 */
#ifndef EDSEL_H
#define EDSEL_H

EXTERN BYTE edcopy();			/* 0x10852 -- copy the selected edit text out, n chars max */
EXTERN WORD edcol();			/* 0x109f4 -- the point's display column */
EXTERN WORD edtopln();			/* 0x10a62 -- the window's top line */
EXTERN WORD edselon();			/* 0x10a78 */
EXTERN WORD edbufno();			/* 0x10a98 */
EXTERN VOID edsel();			/* 0x10ac2 -- make buffer n current */
EXTERN VOID edgoto();			/* 0x10b9c */
EXTERN BYTE edmove();			/* 0x10c5e */

#endif
