/*
 * ROSTER.H - the roster screen's list panels.
 *
 * lists[] (0x348ea, simset.c) holds three, fourteen bytes each:
 * {9,15,8020,8084,36,60,0} is the Tanks panel and {7,7,8020,8012,28,60,0}
 * and {7,7,8065,8012,28,60,0} the two team panels.
 */
#ifndef ROSTER_H
#define ROSTER_H

typedef struct {
	WORD	l_rows;				/* slots across; l_w is l_rows * 4 */
	WORD	l_max;				/* most entries the list may hold */
	WORD	l_x;				/* logical corner */
	WORD	l_y;
	WORD	l_w;				/* pixel size */
	WORD	l_h;
	WORD	l_top;				/* first entry shown */
} LIST;

#endif
