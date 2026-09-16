/*
 * EDCMDS.H - what edcmds.c defines for the other modules.
 */
#ifndef EDCMDS_H
#define EDCMDS_H

/*
 * edcmd (commons.c): the last editing command, as the undo protocol and the
 * Undo menu item (dsgscr.c's undomnu) know it.  It is a BYTE, so these
 * stand for an enum.  undocmd and redocmd hold the same codes.
 */
#define EC_NONE		0		/* nothing to undo: "Can't Undo" */
#define EC_CUT		2		/* "Undo Cut" */
#define EC_PASTE	3		/* "Undo Paste" */
#define EC_TYPING	4		/* "Undo Typing" */
#define EC_CLEAR	5		/* "Undo Clear" */
#define EC_SELECT	6		/* "Undo Select", Select All */
#define EC_REDO		7		/* the last command was Undo: "Redo" */
#define EC_INSERT	9		/* "Undo Insert", the syntax button panel */
#define EC_REPLACE	10		/* search and replace; the menu has no label */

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
