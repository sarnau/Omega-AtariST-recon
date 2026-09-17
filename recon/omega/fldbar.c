/*
 * FLDBAR.C - move the selection bar to one field of the sim setup screen,
 * at 0x2591a.
 *
 * One function, 84 bytes, one link a6 frame and no tail gap, between
 * deltank.c (0x2586a) and setcat.c (0x2596e).  Fields 9, 10 and 11 are the
 * Primary Tank, Other Tanks and Battlefield panels, whose title bars stand
 * at rows 8031, 8048 and 8081 (simset.c's pnltitl calls); selmark() inverts
 * the 60-wide bar at column 8008.  setcat() calls it twice, to take the bar
 * off the old field and put it on the new one, and simset() once at 0x24ee8.
 *
 * The name is simset.c's, which carries the address; setcat.c calls the
 * same function catbar() with no address comment.
 *
 * Flags: the baseline, plus as68 -c -- the dispatch bra and the first two
 * breaks cross a case label and stay word-sized, the last break does not.
 */
#include "portab.h"
#include "coords.h"
#include "fldbar.h"
#include "selmark.h"
#include "simset.h"

VOID fldbar(fld)
WORD fld;
{
	WORD	y;

	switch (fld) {
	case SS_PRIMARY:
		y = AT(31);
		break;
	case SS_OTHERS:
		y = AT(48);
		break;
	case SS_FIELD:
		y = AT(81);
		break;
	}
	selmark(y, AT(8), 60);
}
