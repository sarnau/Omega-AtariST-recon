/*
 * DSPMODE.H - what dspmode.c defines for the other modules.
 */
#ifndef DSPMODE_H
#define DSPMODE_H

/*
 * dspmode(): what the battle screen's map pane shows.
 */
#define DV_CLOSE	0	/* the close view of the field */
#define DV_FIGURES	1	/* text instead of graphics (OPT_NOGRAPH) */
#define DV_SATELLITE	2	/* the satellite view (OPT_SATVIEW) */

EXTERN WORD dspmode();			/* 0x202ca -- which battle view is up */

#endif
