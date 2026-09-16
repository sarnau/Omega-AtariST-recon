/*
 * ROSTER.H - the roster screen's list panels.
 *
 * lists[] (0x348ea, simset.c) holds three, fourteen bytes each: the Tanks
 * panel (TS_POOLROWS rows of NTANK) and the two team panels (TS_TEAMROWS of
 * TS_TEAMROWS).
 */
#ifndef ROSTER_H
#define ROSTER_H

typedef struct {
	WORD	l_rows;				/* rows shown; l_w is l_rows * 4 */
	WORD	l_max;				/* most entries the list may hold */
	WORD	l_x;				/* logical corner */
	WORD	l_y;
	WORD	l_w;				/* pixel size */
	WORD	l_h;
	WORD	l_top;				/* first entry shown */
} LIST;

#endif
