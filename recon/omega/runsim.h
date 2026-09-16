/*
 * RUNSIM.H - what runsim.c defines for the other modules.
 */
#ifndef RUNSIM_H
#define RUNSIM_H

/*
 * The simulation screen's page buttons, counted from 0.
 */
#define RS_NEXT		3	/* Next */
#define RS_PREV		4	/* Prev */
#define RS_VARSH	76	/* the variable page (varproc) */
#define RS_VARSW	65

EXTERN WORD runsim();			/* 0x04a62 */
EXTERN BYTE gaugreg[];			/* 0x3104c -- the six gauges' registers */
EXTERN WORD lampx[];			/* 0x31052 */
EXTERN WORD lampy[];			/* 0x31064 */

#endif
