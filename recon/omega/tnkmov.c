/*
 * TNKMOV.C - move one cybertank to a new battlefield square, at 0x2124a.
 *
 * One function, 384 bytes, one link a6 frame and no tail gap.
 *
 * The tank's own position lives in its interpreter registers: 23 is the row
 * and 22 the column, the same pair tnkat() (0x20762) scans and the same pair
 * the setup loop at 0x1c120 writes before calling fldocc().  This routine
 * reads the old pair with INVGet(), gives up at once if the square has not
 * changed, writes the new pair with INVSet(), and then moves the "a tank
 * stands here" bit across the grid: ori.b #128 into the new cell at 0x212ce
 * and andi.b #127 out of the old one at 0x212ec -- fldocc()'s primitive
 * inlined twice, which is what fldocc.c already records.
 *
 * The repaint then splits three ways on what is on screen:
 *   - the tactical map is up (optchk(2)):  mapcell() the old square and then
 *     the new one, 0x21306 and 0x21316.  That pair is what fixed mapcell's
 *     argument order -- both pushes put the column last.
 *   - otherwise, if this is the tank the display follows: recentre the view
 *     on it (currow/curcol are the centre the viewport helpers at 0x20490 and
 *     0x204b0 subtract 4 from) and drwdisp the whole display.
 *   - otherwise: touch up only what the close view can see.  fldvis() is
 *     !optchk(1) && inview(), so the two calls repaint the vacated square
 *     from the terrain and draw the tank into its new one, and the 12-tick
 *     delay paces a whole turn's worth of these.
 *
 * Two call sites, both in the debugger/monitor's "set a register" path:
 * 0xbd88 and 0x1bfba.  Each has already sorted the value into a row or a
 * column slot and pushes (tank, row, column), so the argument order is the
 * module's usual row-then-column with the tank in front.
 *
 * Names coined here (none was committed before):
 *   tnkmov  0x2124a  this function.
 *   INVSet  0x2ce54  the setter paired with INVGet 0x2cdde: same bounds
 *                    check, and its Error() text at 0x359b6 is a second,
 *                    literal copy of INVGet's "INVGet %d/%d %d/%d" at
 *                    0x359a2 -- Alcyon pools nothing, so the original
 *                    duplicated the message and never edited the name.
 *   optchk   0x202ac  (dispbits & mask) == mask over the word at 0x39278.
 *   fldvis  0x20730  !optchk(1) && inview(row, col).
 *   fldrdw  0x207d2  repaint one battlefield square in whichever view is up.
 *   shwtank  0x2174c  draw or erase one tank in the close view.
 *   mapset   0x21d16  store the view origin; called (column, row) here and
 *                    identically at 0x21228, and (0, 0) at 0x21dde.
 *   drwdisp  0x2167c  repaint the whole current display.
 *   delay   0x2095a  spin on timrd() for n 75 Hz ticks.
 *   currow   0x390e2, curcol 0x39142 -- BYTE, the 9x9 viewport centre that
 *                    0x204b0 / 0x20490 turn into its top-left corner.
 *
 * No string literals are referenced.
 *
 * Flags: the baseline plus -@idx2d (the fldmap[row][col] shape, as in
 * mapcell.c) and -W (the (BYTE) -1 argument at 0x213a4 is loaded move.b and
 * then promoted with ext.w; without -W the ext.w is dropped and the module
 * comes out 382 bytes).
 */
#include "portab.h"

EXTERN WORD INVGet();			/* 0x2cdde -- read tank register */
EXTERN VOID INVSet();			/* 0x2ce54 -- write tank register */
EXTERN WORD optchk();			/* 0x202ac -- are these display bits on */
EXTERN WORD fldvis();			/* 0x20730 -- square visible in the close view */
EXTERN VOID fldrdw();			/* 0x207d2 -- repaint one battlefield square */
EXTERN VOID shwtank();			/* 0x2174c -- draw or erase one tank */
EXTERN VOID mapcell();			/* 0x22126 -- repaint one map square */
EXTERN VOID mapset();			/* 0x21d16 -- set the view origin */
EXTERN VOID drwdisp();			/* 0x2167c -- repaint the current display */
EXTERN VOID delay();			/* 0x2095a -- spin for n ticks */

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN BYTE currow;			/* 0x390e2 -- viewport centre row */
EXTERN BYTE curcol;			/* 0x39142 -- viewport centre column */

VOID tnkmov(t, row, col)
WORD	t;
WORD	row;
WORD	col;
{
	WORD	orow;
	WORD	ocol;

	orow = INVGet(t, 23);
	ocol = INVGet(t, 22);
	if (row == orow && col == ocol)
		return;
	INVSet(t, 23, row);
	INVSet(t, 22, col);
	fldmap[row][col] |= 0x80;
	fldmap[orow][ocol] &= 0x7f;
	if (optchk(2)) {
		mapcell(orow, ocol);
		mapcell(row, col);
	} else if (t == curtank) {
		currow = row;
		curcol = col;
		mapset(curcol - 1, currow - 1);
		drwdisp();
	} else {
		if (fldvis(orow, ocol))
			fldrdw(orow, ocol, 0);
		if (fldvis(row, col))
			shwtank(t, (BYTE) -1);
		delay(12L);
	}
}
