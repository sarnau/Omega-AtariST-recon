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

EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */
EXTERN VOID mapset();			/* 0x21d16 */
EXTERN WORD dspmode();			/* 0x202ca -- which battle view is up */
EXTERN VOID drwdisp();			/* 0x2167c */

EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN BYTE currow;			/* 0x390e2 -- viewport centre row */
EXTERN BYTE curcol;			/* 0x39142 -- viewport centre column */

VOID seltank(tank, redraw)
WORD tank;
BYTE redraw;
{
	curtank = tank;
	currow = INVGet(curtank, 23);
	curcol = INVGet(curtank, 22);
	mapset(curcol - 1, currow - 1);
	if (redraw && dspmode() == 0)
		drwdisp();
}
