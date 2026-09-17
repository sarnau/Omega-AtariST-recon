/*
 * DUPSCR.H - what dupscr.c defines for the other modules.
 */
#ifndef DUPSCR_H
#define DUPSCR_H

/*
 * The Duplicator's items, counted from 0.
 */
#define DU_PANE		3	/* tnkpane()'s items start here */
#define DU_SELECT	7	/* Select / De-Select */
#define DU_DEST		8	/* Destination / Copy */
#define DU_CLEAR	9	/* Clear / Cancel */
#define DU_CAT		10	/* the first category, Tank Designs */
#define DU_CATLAST	14	/* the last, Tanks */

EXTERN WORD dupscr();			/* 0x0e21c */
EXTERN WORD align4();			/* 0x0e55e */
EXTERN VOID ttldraw();			/* 0x0e570 */
EXTERN WORD ttlhit();			/* 0x0e5cc */
EXTERN VOID ttlmark();			/* 0x0e660 */

#endif
