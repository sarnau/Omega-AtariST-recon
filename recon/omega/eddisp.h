/*
 * EDDISP.H - what eddisp.c defines for the other modules.
 */
#ifndef EDDISP_H
#define EDDISP_H

EXTERN VOID EdDisplay();		/* 0x110d2 */
EXTERN VOID EdScroll();			/* 0x1131a -- "No window in EdScroll" */
EXTERN WORD edclean();			/* 0x11542 */
EXTERN VOID edtocol();			/* 0x11566 */
EXTERN VOID EdSetPoint();		/* 0x115de */

#endif
