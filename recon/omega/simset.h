/*
 * SIMSET.H - what simset.c defines for the other modules.
 */
#ifndef SIMSET_H
#define SIMSET_H

/*
 * The simulation setup's items, counted from 0.  curlist holds the list
 * that has the keyboard (SS_FILES or SS_TANKS) and curfld the field being
 * filled (SS_PRIMARY .. SS_FIELD).
 */
#define SS_PANE		3	/* tnkpane()'s items start here */
#define SS_FILES	6	/* its file list, SS_PANE + FP_FILES */
#define SS_SELECT	7	/* Select / De-Select */
#define SS_CATEGORY	8	/* Category: on to the next field */
#define SS_PRIMARY	9	/* the Primary Tank field */
#define SS_OTHERS	10	/* the Other Tanks field */
#define SS_FIELD	11	/* the Battlefield field */
#define SS_TANKS	12	/* the other tanks' rows */
#define SS_SCROLL	13	/* their scroll bar */
#define SS_BARLEN	7	/* its length */
#define SS_NROWS	5	/* the other tanks' rows shown */
#define SS_FIELDH	6	/* a field's size */
#define SS_FIELDW	60
#define SS_TANKSH	20	/* their size */
#define SS_TANKSW	62

#include "roster.h"

EXTERN WORD simset();			/* 0x24baa */
EXTERN LIST lists[3];			/* 0x348ea -- the three list panels */
EXTERN BYTE panes[];			/* 0x34914 -- {2, 1, 0}: pane -> list */
EXTERN WORD curteam;			/* 0x36fb4 -- the team being edited */
EXTERN WORD curfld;			/* 0x36fb6 -- SS_PRIMARY .. */
EXTERN WORD othtop;			/* 0x36fb8 -- first entry the Other Tanks panel shows */
EXTERN WORD dstteam;			/* 0x36fba -- where the action button moves a tank to */

#endif
