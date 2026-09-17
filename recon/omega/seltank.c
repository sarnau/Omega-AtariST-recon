/*
 * SELTANK.C - make one cybertank the one the battle display follows,
 * at 0x211ca.
 *
 * One function, 128 bytes, one link a6 frame and no tail gap, between
 * drwstep.c (0x21110) and tnkmov.c (0x2124a).  Six callers, all by jsr:
 * batmenu (twice), btllist, batlset, simctl's picktnk and rdbatl.
 *
 * curtank takes the new index, the viewport centre is read back from the
 * tank's own interpreter registers -- 23 the row, 22 the column, the pair
 * tnkmov() keeps -- and mapset() is given the corner one square up and left
 * of it, the same three statements btlscr.c opens the battle screen with.
 * The second argument is the redraw flag: battle setup (0x1c454) and the
 * replay loader pass 0, everything else (BYTE) -1; it is a char parameter,
 * read as the low byte at 11(a6).  The display is repainted only while the
 * tactical view (dspmode() == 0) is up.
 *
 * Flags: the baseline alone; only -p and -v are load-bearing.  Concatenated
 * with drwstep.c below and tnkmov.c above under the union of their command
 * lines (-Q -W -@idx2d) all three are byte-identical: no conflict, which is
 * weak evidence only.
 */
#include "portab.h"
#include "commons.h"
#include "drwdisp.h"
#include "dspmode.h"
#include "invget.h"
#include "mapset.h"
#include "seltank.h"
#include "tnkrec.h"

VOID seltank(tank, redraw)
WORD tank;
BYTE redraw;
{
	curtank = tank;
	currow = INVGet(curtank, R_TANKY);
	curcol = INVGet(curtank, R_TANKX);
	mapset(curcol - 1, currow - 1);
	if (redraw && dspmode() == DV_CLOSE)
		drwdisp();
}
