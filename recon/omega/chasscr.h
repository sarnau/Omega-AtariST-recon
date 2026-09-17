/*
 * CHASSCR.H - what chasscr.c defines for the other modules.
 */
#ifndef CHASSCR_H
#define CHASSCR_H

/*
 * The chassis designer's items, counted from 0.
 */
#define CH_PAGE		0	/* the six part pages, CH_PAGE + page */
#define CH_SPECS	6	/* Specifications */
#define CH_GROUP	7	/* the radio group of the rows */
#define CH_ROW		8	/* the first row; CH_ROW + i is row i */
#define CH_ROWLAST	18	/* the eleventh row */
#define CH_LABELW	16	/* a row's label and its padding */

EXTERN WORD chasscr();			/* 0x0a08a */

#endif
