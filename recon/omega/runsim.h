/*
 * RUNSIM.H - what runsim.c defines for the other modules.
 */
#ifndef RUNSIM_H
#define RUNSIM_H

/*
 * The tiles runsim() draws besides the backdrops: DEBUG.TLB's rule under
 * the test run's variable pane, and COMBAT.TLB's number boxes and the
 * battle count's bar plate (setbatl).
 */
#define DBG_RULE	1
#define CB_BARPLATE	1
#define CB_NUMBOX	2

/*
 * A clearance evaluation (SM_EVAL) always runs RS_NEVAL battles; a
 * simulation runs nbattle, the count set on the battle screen.
 */
#define RS_NEVAL	10

/*
 * The simulation screen's page buttons, counted from 0.
 */
#define RS_NEXT		3	/* Next */
#define RS_PREV		4	/* Prev */

/*
 * The mode's menu, RS_MENU on the bar after the desk menu: MNU_SIM,
 * MNU_EVAL or MNU_DEBUG.  batmenu() switches on RS_KEY(simmode, item).
 * EV_SOUND and DB_SOUND are the same item, so the test run's sound goes
 * through EV_SOUND wherever the code only tells SM_SIM apart.
 */
#define RS_MENU		2
#define RS_KEY(m, i)	((i) + ((m) << 4))
#define RS_ITEM(k)	((k) & 15)
#define SN_RESTART	1	/* Simulation */
#define SN_BATTLES	2	/* Set Number of Battles */
#define SN_POSITION	3	/* Position CyberTanks */
#define SN_SATVIEW	4
#define SN_NUMBERS	5
#define SN_GRAPHICS	6
#define SN_SOUND	7
#define SN_SAVE		8
#define SN_EXIT		9
#define EV_SATVIEW	1	/* Evaluation */
#define EV_GRAPHICS	2
#define EV_SOUND	3
#define EV_SAVE		4
#define EV_EXIT		5
#define DB_RESTART	1	/* Debugger */
#define DB_SATVIEW	2
#define DB_SOUND	3
#define DB_TRACE	5
#define DB_STEP		6
#define DB_EXIT		8
#define RS_VARSH	76	/* the variable page (varproc) */
#define RS_VARSW	65

EXTERN WORD runsim();			/* 0x04a62 */
EXTERN BYTE gaugreg[];			/* 0x3104c -- the six gauges' registers */
EXTERN WORD lampx[];			/* 0x31052 */
EXTERN WORD lampy[];			/* 0x31064 */

#endif
