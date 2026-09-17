/*
 * TEAMSEL.H - what teamsel.c defines for the other modules.
 */
#ifndef TEAMSEL_H
#define TEAMSEL_H

/*
 * The team selection's items, counted from 0.
 */
#define TS_SELECT	0	/* Select Tank */
#define TS_SWITCH	1	/* Switch Team */
#define TS_INIT		2	/* Init Team */
#define TS_SCROLL	3	/* the pool's scroll bar */
#define TS_POOL		4	/* the pool; TS_POOL + n is team n */
#define TS_TEAM1	5
#define TS_TEAM2	6
#define TS_TITLE1	7	/* team 1's title */
#define TS_TITLE2	8	/* team 2's title */
#define TS_BARLEN	23	/* the pool's scroll bar length */
#define TS_POOLROWS	9	/* the pool's rows shown */
#define TS_TEAMROWS	7	/* a team's rows, and its most tanks */
#define TS_POOLH	36	/* the pool's height */
#define TS_TEAMH	28	/* a team's */
#define TS_LISTW	62	/* their width */
#define TS_TITLEH	8	/* a team title's size */
#define TS_TITLEW	60

EXTERN WORD teamsel();			/* 0x25e32 */

#endif
