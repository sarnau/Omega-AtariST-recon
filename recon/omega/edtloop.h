/*
 * EDTLOOP.H - what edtloop.c defines for the other modules.
 */
#ifndef EDTLOOP_H
#define EDTLOOP_H

/*
 * The dialogs' item numbers, counted from 0 in the order dlgadd() creates
 * them.  The editor's: dlgnul, the tank-info pane, the program list, the
 * edit area and the button panel.  The operand dialog's: dlgnul, the
 * tank-info pane, the operand field, OK, for a branching statement
 * (synkind() 2) the two Branch-To areas, then the title and the panel.
 * dlgrun() returns the item that ended the dialog.
 */
#define ED_LIST		2	/* the editor's program list */
#define ED_PANEL	4	/* its button panel (butproc) */
#define OD_OK		3	/* OK: take the operand */
#define OD_BRANCH	4	/* the first Branch-To area */
#define OD_PANEL	5	/* the button panel: start again */
#define OD_BRPANEL	7	/* after the Branch-To areas */

/*
 * Their sizes: the program list's scroll bar, the editor's text window and
 * text area (the operand dialog's panel covers the same), the button panel, the operand
 * field, a Branch-To area and the operand dialog's title.
 */
#define ED_LISTLEN	43
#define ED_ROWS		14	/* its lines; a page is one fewer */
#define ED_COLS		34
#define ED_TEXTH	57
#define ED_TEXTW	138
#define OD_FIELDH	5
#define ED_PANELH	27
#define ED_PANELW	160
#define OD_FIELDW	50
#define OD_BRANCHH	6
#define OD_BRANCHW	44
#define OD_TITLEH	6

EXTERN VOID oprdlg();			/* 0x0f6e6 */
EXTERN VOID edtloop();			/* 0x0fa16 -- the editor's dialog loop */

#endif
