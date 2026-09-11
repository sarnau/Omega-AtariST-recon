/*
 * FLDSET.C - set one battlefield square's terrain, at 0x208b6.
 *
 * One function, 164 bytes, one link a6 frame and no tail gap.  explode.c
 * (0x213ca) declares it at this address and calls it fldset(y, x, code);
 * all nine call sites push (row, column, code) with the code last.
 *
 * The code is bounded to 0..95 -- the size of the terrain class table
 * terrtyp at 0x32f1e -- and the square to the 64x64 map by the predicate at
 * 0x2037a, which is nothing but "row >= 0 && row < 64 && col >= 0 &&
 * col < 64" returning 0 or 1, so it is named onmap() here.  A square off
 * either end is simply dropped.
 *
 * The write is the whole cell byte, so it clears bit 7 -- the "a cybertank
 * stands here" flag mapcell.c and drwblip.c read.  It is put back by asking
 * tnkat() (0x20762) whether a tank really is standing there; tnkat() returns
 * the tank's index plus one, or zero, so the value is used as a truth value
 * only.  The one code that skips that restore is 83, the start marker
 * drwstrt.c paints: 0x672a/0x6752 and 0x1e86e/0x1e896 call fldset() with 83
 * and the start squares strty/strtx (0x39033/0x39035) and the pair beside
 * them (0x39034/0x39036), and those squares must not be left flagged as
 * occupied.  Finally fldrdw() (0x207d2) repaints the square in whichever
 * view is up, mode 2 -- the same mode drwstep.c uses to paint a square back
 * as it stands.
 *
 * The three gates are written as three unbraced "if (...) return;" and each
 * is one inverted branch to the epilogue; the first two displacements are
 * 144 and 130, so the original's word-encoded branches are forced.
 *
 * No string literals are referenced.
 *
 * Flags: the baseline plus -@idx2d, for fldmap[y][x] exactly as mapcell.c
 * and tnkmov.c have it.  Without it the row address and the column index
 * swap registers in both subscripts.
 */
#include "portab.h"

EXTERN WORD onmap();			/* 0x2037a -- is (row, col) on the 64x64 map */
EXTERN WORD tnkat();			/* 0x20762 -- which tank is on (row, col) */
EXTERN VOID fldrdw();			/* 0x207d2 -- repaint one square */

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

VOID fldset(y, x, code)
WORD	y;
WORD	x;
BYTE	code;
{
	if (code < 0)
		return;
	if (code >= 96)
		return;
	if (!onmap(y, x))
		return;
	fldmap[y][x] = code;
	if (code != 83 && tnkat(y, x))
		fldmap[y][x] |= 0x80;
	fldrdw(y, x, 2);
}
