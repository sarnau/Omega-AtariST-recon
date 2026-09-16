/*
 * TNKPANE.H - what tnkpane.c defines for the other modules.
 */
#ifndef TNKPANE_H
#define TNKPANE_H

/*
 * The file pane's items, counted from fsitem in the order tnkpane() adds
 * them.
 */
#define FP_PATH		0	/* the path pop-up (fsclimb) */
#define FP_DRIVE	1	/* the drive pop-up (fsdisk) */
#define FP_SCROLL	2	/* the list's scroll bar (fsscrl) */
#define FP_FILES	3	/* the file list (catclik) */
#define FP_ACTION	4	/* the button a screen adds after the pane */

/*
 * Its sizes: the pop-ups' least widths and the scroll bar's length.
 */
#define FP_PATHW	16
#define FP_DRIVEW	10
#define FP_BARLEN	11
#define FP_FILESW	60

EXTERN VOID tnkpane();			/* 0x14cc4 -- the scrolling list pane */
EXTERN WORD fsenter();			/* 0x14e22 */
EXTERN VOID fsgetnm();			/* 0x14e8a */
EXTERN VOID fsext();			/* 0x14f0c -- set the list pane's filter */
EXTERN VOID setdirs();			/* 0x14f3e */
EXTERN VOID edcurs();			/* 0x14f4e */

#endif
