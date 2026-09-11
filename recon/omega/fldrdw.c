/*
 * FLDRDW.C - repaint one battlefield square in whichever view is up, at
 * 0x207d2.
 *
 * One function, 228 bytes, one link a6 frame and no tail gap.  It is the
 * bridge between the two coordinate systems: the 9x9 tactical viewport,
 * where fldxy() (0x20518) gives the pixel corner Tdraw() takes, and the
 * 64x64 colour-block map, which mapcell() (0x22126) paints with fillrec()
 * at one logical unit a square.  Nothing here chooses a surface by itself;
 * it asks fldvis() which surface is showing.
 *
 * fldvis() (0x20730) is "option bit 1 is clear and inview(row, col)", so a
 * false answer means the tactical viewport is not the live display.  In
 * that case the only other thing that can be showing the square is the map,
 * which is option bit 2 -- the same pair dspmode() (0x202ca) folds into a
 * single 2/1/0 answer -- and optchk(2) is asked directly rather than
 * through dspmode(), because only one of the two arms is wanted.  That arm
 * is the jsr at 0x20802 committed mapcell.c names as its own caller, "a
 * move that was refused: the square is repainted as it stands".
 *
 * On the viewport arm the square is range-checked first.  0x2037a is the
 * plain 0 <= row < 64 && 0 <= col < 64 test on the 64x64 grid -- no view,
 * no scroll origin, just the array bounds -- and it has three callers,
 * 0x20636 inside drwfld(), 0x20816 here and 0x208de inside fldset().  It is
 * the grid's own membership test where inview() (0x203b4) is the viewport's,
 * so onmap is my name for it; no committed module names it yet.
 *
 * The third argument selects whether a tank standing on the square counts.
 * Nine call sites, and they only ever pass 0 or 2:
 *   0x2094e  the tail of fldset() (0x208b6), 2 -- the repaint step committed
 *            explode.c reaches through fldset(y, x, i).
 *   0x211be  drwstep(), 2 -- committed drwstep.c writes fldrdw(y, x, 2)
 *            to put the square back after the arrow has flashed.
 *   0x20af0, 0x20b04, 0x20b20, 0x20b38  four in a row on (row - 1, col),
 *            (row, col), (row - 1, col + 1), (row, col + 1), all 2.
 *   0x20e8c  2, after an optional delay().
 *   0x27dc   0, outside this region, right after a cell byte is stored.
 *   0x2138a  0, under its own fldvis() test.
 * With 2 the square is handed to tnkat() (0x20762), which returns the index
 * of the tank standing there plus one, or zero; a hit is repainted by
 * shwtank() (0x2174c), which is why the argument is --t -- committed
 * shwtank.c already records this site as "shwtank(--t, TRUE) in the square
 * repainter ... hence the predecrement", and the flag it builds as
 * moveb #-1 / ext.w is the BYTE-typed TRUE its second parameter takes.
 * With 0, or with no tank there, the square gets its terrain glyph instead:
 * Tdraw(y, x, 3, fldmap[row][col] & 0x7f), the same group-3 tile draw
 * committed drwtank.c and drwstrt.c use, with bit 7 -- "a cybertank stands
 * here" -- masked off.
 *
 * t is cleared before the visibility test rather than inside the arm that
 * uses it: clr.w -6(a6) is the first instruction after the link.
 *
 * No string literals are referenced.
 *
 * Flags: the baseline, plus -W for the (BYTE) -1 handed to shwtank() (as
 * committed explode.c has it), -@idx2d for fldmap[row][col] (mapcell's
 * flag), and -@prevh, which is new -- see the report.  --t as an argument
 * is done for effect and then the destination is pushed; here the original
 * loads the destination into d0 after the subq and pushes from there, the
 * same "work it out in a register and push once" -Q already gives ?:.
 */
#include "portab.h"

EXTERN WORD fldvis();			/* 0x20730 -- is the square in the viewport */
EXTERN WORD optchk();			/* 0x202ac -- are all these option bits set */
EXTERN VOID mapcell();			/* 0x22126 -- paint the square on the map */
EXTERN WORD onmap();			/* 0x2037a -- is (row, col) on the 64x64 grid */
EXTERN WORD tnkat();			/* 0x20762 -- which tank is here: index + 1 */
EXTERN VOID fldxy();			/* 0x20518 -- square -> viewport pixel corner */
EXTERN VOID shwtank();			/* 0x2174c -- repaint one tank */
EXTERN VOID Tdraw();			/* 0x17208 */

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

VOID fldrdw(row, col, mode)
WORD	row;
WORD	col;
WORD	mode;
{
	WORD	y;
	WORD	x;
	WORD	t;

	t = 0;
	if (!fldvis(row, col)) {
		if (optchk(2))
			mapcell(row, col);
	} else if (onmap(row, col)) {
		if (mode == 2)
			t = tnkat(row, col);
		fldxy(row, col, &y, &x);
		if (t)
			shwtank(--t, (BYTE) -1);
		else
			Tdraw(y, x, 3, fldmap[row][col] & 0x7f);
	}
}
