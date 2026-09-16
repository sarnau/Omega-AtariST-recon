/*
 * FLDSTEP.C - step one battlefield square in a compass direction, at
 * 0x21a3c.
 *
 * The caller hands in a square as (row, col), a direction 0..7 and a pair
 * of WORD pointers, and gets the neighbouring square back through them.
 * The two delta tables are the eight compass points taken clockwise from
 * north: dir 0 is (-1, 0), dir 2 is (0, +1), dir 4 is (+1, 0), dir 6 is
 * (0, -1).  The heading glyph the caller at 0x21110 draws confirms the
 * origin -- it picks image 15 + dir for dir 1..7 and image 23 for dir 0,
 * so images 16..23 are the eight arrows and the one dir 0 gets sits at the
 * end of that run.
 *
 * `lim' chooses how far the step may go.  The two three-entry tables are a
 * low and a high bound, so lim 0 is -127..128 -- no limit worth the name --
 * lim 1 is 0..63, the whole 64x64 grid at 0x39f0e, and lim 2 is 1..63,
 * which keeps the step off row 0 and column 0.  A step that leaves the
 * chosen window, or a direction outside 0..7, returns 0 and puts the
 * square the caller passed in back through the two pointers, so a caller
 * may use them unconditionally.
 *
 * Two call sites, both in this block: 0x2113e steps the cursor of the
 * tactical map with lim 1 and then asks 0x20730 whether the new square is
 * in view before redrawing the heading arrow; 0x21bce steps the current
 * tank with lim 2 and, on success, clears the "a tank stands here" bit out
 * of the square it left.  The argument order is the module's own -- row
 * first, then column, the same way tnkat(), inview() and fldxy() take it.
 *
 * The four tables are defined in sndfx.c, at the head of the battlefield
 * file's table run 0x337ea..0x338cc (see sndfx.c): they lie ahead of
 * sndfx's literal, so no module linked after it can own them.
 */
#include "portab.h"

EXTERN WORD stplo[];			/* 0x338a0 -- lowest square, sndfx.c */
EXTERN WORD stphi[];			/* 0x338a6 -- highest square, sndfx.c */
EXTERN WORD stpdcol[];			/* 0x338ac -- column step, sndfx.c */
EXTERN WORD stpdrow[];			/* 0x338bc -- row step, sndfx.c */

BYTE fldstep(row, col, dir, nrow, ncol, lim)
WORD row;
WORD col;
WORD dir;
WORD *nrow;
WORD *ncol;
WORD lim;
{
	BYTE ok;

	ok = -1;
	if (dir >= 0 && dir < 8) {
		*nrow = row + stpdrow[dir];
		*ncol = col + stpdcol[dir];
		if (*ncol < stplo[lim] || *ncol > stphi[lim]
		    || *nrow < stplo[lim] || *nrow > stphi[lim])
			ok = 0;
	} else
		ok = 0;
	if (!ok) {
		*nrow = row;
		*ncol = col;
	}
	return (ok);
}
