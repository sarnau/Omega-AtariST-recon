/*
 * SRCHDLG.H - what srchdlg.c defines for the other modules.
 */
#ifndef SRCHDLG_H
#define SRCHDLG_H

/*
 * The search dialog's items, counted from 0.
 */
#define SR_EDIT		2	/* the search text */
#define SR_DONE		3	/* Done */
#define SR_SEARCH	4	/* Search, Next or Skip */
#define SR_REPLACE	5	/* Replace With */
#define SR_DOONE	6	/* Do One */
#define SR_DOALL	7	/* Do All */
#define SR_TITLE	8	/* the title (ttlclik) */
#define SR_PANEL	9	/* the button panel */
#define SR_FIELDH	5	/* the search text's size */
#define SR_FIELDW	50
#define SR_TITLEH	6	/* the title's height */

EXTERN VOID bartitl();			/* 0x0ec30 */
EXTERN VOID brchsel();			/* 0x0ecfe */
EXTERN VOID edvscrl();			/* 0x0ed56 */
EXTERN WORD srcidle();			/* 0x0edda */
EXTERN VOID srchttl();			/* 0x0ee22 */
EXTERN VOID ttlclik();			/* 0x0ee94 */
EXTERN BYTE edfind();			/* 0x0eeaa */
EXTERN VOID srchdo();			/* 0x0ef26 */
EXTERN VOID srchdlg();			/* 0x0eff4 */

#endif
