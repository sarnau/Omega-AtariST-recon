/*
 * EDCMDS.H - what edcmds.c defines for the other modules.
 */
#ifndef EDCMDS_H
#define EDCMDS_H

EXTERN VOID edreset();			/* 0x0914e */
EXTERN VOID EdSaveUndo();		/* 0x0918e -- snapshot for undo */
EXTERN BOOLEAN edundo();		/* 0x091d2 */
EXTERN BOOLEAN edcopyc();		/* 0x09258 */
EXTERN VOID edcut();			/* 0x092cc */
EXTERN BYTE edpaste();			/* 0x09308 */
EXTERN VOID edclear();			/* 0x09362 */
EXTERN VOID edselal();			/* 0x093a6 */
EXTERN BOOLEAN rdcyb();			/* 0x093f8 */
EXTERN VOID ednew();			/* 0x09498 */
EXTERN BOOLEAN edopen();		/* 0x09522 */
EXTERN VOID edprint();			/* 0x095a0 -- print the listing */

#endif
