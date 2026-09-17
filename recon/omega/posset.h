/*
 * POSSET.H - what posset.c defines for the other modules.
 */
#ifndef POSSET_H
#define POSSET_H

/*
 * The start position screen's items, counted from 0.
 */
#define PS_GRID		3	/* the eight direction buttons (posgrid) */
#define PS_GRIDLAST	10
#define PS_TEAM		11	/* Team 1; PS_TEAM + 1 is Team 2 */

/*
 * The compass buttons' tiles, gridflg[].  The four straight ones are set
 * 0's scroll bar arrows (IMG_UP, ...); the diagonals and the centre are
 * POSIT.TLB's, which the screens load as group POSIT_SET (TG_PANEL), and
 * posgrid() adds the group to them.
 */
#define POSIT_SET	TG_PANEL
#define PT_PANEL	1	/* the side panel the buttons sit on */
#define PT_NE		2	/* north-east */
#define PT_NW		4
#define PT_SE		6
#define PT_SW		8
#define PT_CENTRE	10	/* the centre: keypad 5 */

EXTERN WORD posset();			/* 0x17b0c */
EXTERN WORD poskey();			/* 0x17e72 */
EXTERN VOID posgrid();			/* 0x17ebe */
EXTERN VOID posclik();			/* 0x17fa4 */
EXTERN VOID setteam();			/* 0x1814a */
EXTERN VOID teamtxt();			/* 0x1821a */
EXTERN VOID posmenu();			/* 0x182b8 */
EXTERN WORD gridval[];			/* 0x32c1c */
EXTERN WORD gridflg[];			/* 0x32c2e */
EXTERN WORD gridx[];			/* 0x32c40 */
EXTERN WORD gridy[];			/* 0x32c52 */
EXTERN BYTE posdx[];			/* 0x32c64 */
EXTERN BYTE posdy[];			/* 0x32c6c */
EXTERN BYTE nopos[];			/* 0x32c74 */
EXTERN BYTE posteam;			/* 0x36ee8 */

#endif
