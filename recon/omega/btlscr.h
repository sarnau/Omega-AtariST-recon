/*
 * BTLSCR.H - what btlscr.c defines for the other modules.
 */
#ifndef BTLSCR_H
#define BTLSCR_H

/*
 * The battle screen's items, counted from 0.
 */
#define BS_GRID		3	/* the nine direction buttons (posgrid) */
#define BS_SCROLL	12	/* the tank list's scroll bar */
#define BS_TANKS	13	/* the tank list */
#define BS_BARLEN	11	/* its scroll bar's length */
#define BS_NROWS	5	/* the tank list's rows shown */
#define BS_ROWH		5	/* a row's height */
#define BS_TANKSH	25	/* the tank list's size */
#define BS_TANKSW	68

/*
 * saveqry()'s buttons.
 */
#define SQ_RESUME	1
#define SQ_SAVE		2

EXTERN BOOLEAN saveqry();		/* 0x07e88 */
EXTERN VOID btlopts();			/* 0x07fa4 */
EXTERN WORD btlscr();			/* 0x08000 */
EXTERN WORD pedkey();			/* 0x08346 */
EXTERN VOID posinfo();			/* 0x084e4 */
EXTERN VOID posmtgl();			/* 0x085c8 */
EXTERN VOID posshow();			/* 0x0862c */
EXTERN VOID posdir();			/* 0x0865c */
EXTERN BYTE poskeys[16];		/* 0x31236 */
EXTERN BYTE *posmnam[];			/* 0x31246 */
EXTERN WORD posmode;			/* 0x36770 */
EXTERN WORD lsttop;			/* 0x36772 */
EXTERN BYTE mnuopt6;			/* 0x36774 */
EXTERN WORD prevtop;			/* 0x36776 */
EXTERN BYTE mnuopt7;			/* 0x36778 */
EXTERN BYTE tnkicon;			/* 0x3677a */

#endif
