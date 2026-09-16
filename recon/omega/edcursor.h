/*
 * EDCURSOR.H - what edcursor.c defines for the other modules.
 */
#ifndef EDCURSOR_H
#define EDCURSOR_H

EXTERN VOID edhilit();			/* 0x12674 */
EXTERN VOID edcxor();			/* 0x127cc */
EXTERN VOID edchide();			/* 0x1285a -- hide the cursor on a row */
EXTERN VOID edctick();			/* 0x12894 */
#ifndef EDTYPE_WORD		/* edarea.c: edtype() as WORD */
EXTERN BYTE edtype();			/* 0x1296e */
#endif

#endif
