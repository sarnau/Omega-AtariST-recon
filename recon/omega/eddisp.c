/*
 * EDDISP.C - the text editor's screen refresh: the whole-window redraw, the
 * hardware scroll, the "is a redraw pending" test and the two routines that
 * move the point to a screen position, at 0x110d2..0x11670 (1438 bytes).
 *
 * Five link a6 frames, no tail gap, and 70 bytes of .data at 0x32414 --
 * "No window in EdDisplay", "No window in EdScroll", "No window in
 * EdSetPoint" -- directly before EdShowPnt's string at 0x3245a.
 *
 *   0x110d2  EdDisplay  584  repaint the window and move the cursor block
 *   0x1131a  EdScroll   552  scroll the window by n lines, or to line `line'
 *   0x11542  edclean     36  is a redraw pending?
 *   0x11566  edtocol    120  advance the point to display column col
 *   0x115de  EdSetPoint 146  put the point at window row, column col
 *
 * EDDISPLAY(all) is the single repaint entry.  all == 2 first takes the
 * cursor block down -- the whole window if ew_17 is set, just the flagged
 * line if ew_18 is -- and then clears both flags and `all' itself, which is
 * how logdlg.c's EdDisplay(2) says "erase, do not draw".  Otherwise the
 * point is parked in mark 2, mark 3 (the window's top line) is made the
 * point, and one of two redraws runs: with only ew_18 set, the single line
 * ew_14 is stepped to and drawn; with `all' or ew_17, every row is drawn.
 * Then the point comes back, its (row, col) is computed from edline and the
 * top line -- off-screen counts as column 0 -- and if the cursor has moved
 * the old highlight is extended with edhilit() (or the block erased, when
 * the window shows no selection) before ew_row/ew_col take the new place.
 * A cursor that did not move gets a blink tick instead.  Both redraw flags
 * are cleared on the way out.
 *
 * EDSCROLL(n, line) has three arms.  n == 0 goes to an absolute line, and
 * does nothing at all if the window already starts there.  |n| > 2 is too
 * far to be worth the blitter: edscrln() moves the top mark and EdDisplay()
 * repaints.  |n| <= 2 is the smooth case -- scrlrec() slides the window's
 * rectangle by 4 * n in the 4000-unit coordinate space, the cursor row
 * follows (or the block is erased if it has scrolled out), and only the
 * rows the scroll exposed are drawn: from the top going down for n < 0,
 * from the bottom coming up for n > 0.
 *
 * EDTOCOL(col) is wordwid()'s loop (edbswap.c 0x12a46) walking the point
 * rather than measuring: tab (9) and its soft twin (1) run the column out
 * to the next multiple of four, and it stops at the end of the text, at a
 * newline, or when col is reached.  EDSETPOINT(row, col) clamps the row
 * into the window, steps that many lines from the top mark and finishes
 * with edtocol() -- the two together are how a mouse click becomes a point.
 *
 * NAMES.  EdDisplay, EdScroll and EdSetPoint are the binary's own, from
 * their three Error() strings; edclean is committed logdlg.c's; edcol,
 * edgoto, ednextl, edsetmk, edmark, eddrwln, edscrln, edhilit, edchide,
 * edctick, edline, edcur, edwin, edend and struct edwin are committed
 * spellings (edwin.c, edcursor.c, eddrwln.c, edbswap.c, fspane.c).
 * COINED: edtocol 0x11566, and edtopln 0x10a62 -- `return
 * edbufp->eb_mk[3].mk_line', the line the window starts at.
 *
 * BYTE-IDENTICAL: 1438 bytes of text, 0 masked and 0 strong mismatches, and
 * 70 bytes of data identical to the image.  Each function alone, and the
 * module, matches once in the text.
 *
 * FLAGS: the base WITHOUT -q, plus -J -X -M -W and the new -@eqopadr; as68
 * without -r.  -@eqopadr is EdScroll's `edwin->ew_row -= n': -U already
 * loads a word destination reached through a pointer into a data register,
 * operates and stores it back, but it spends a second data register on an
 * addressable right operand.  The original does not -- move.w 10(a0),d0 /
 * sub.w 8(a6),d0 / move.w d0,10(a0) at 0x1141a.  That shape and its add
 * twin at 0x26a96 are the only two load/operate/store sites in OMEGA.PRG
 * whose base is not a6; every a6 one already renders the right operand in
 * place through ctasg09v.  With the flag off, all 342 omega objects and the
 * 112-object library corpus are byte-for-byte what they were.
 *
 * BOUNDARY with edshow.c at 0x11670: NO conflict.  Each of this file's
 * -J -M -W -@eqopadr leaves edshow.c byte-identical, each of edshow.c's
 * -K -@bopidx -@leftmd -@bopaddc leaves this file byte-identical, and
 * edshow.c does not need the -q or the as68 -r that this file must drop.
 * Under the union the two concatenate byte-identically -- 2560 bytes of text
 * at 0x110d2 and 94 bytes of data at 0x32414, 0 mismatches either way.  That
 * is weak (Alcyon compiles function by function) but it is the first pairing
 * in this subsystem with no conflict at all.
 *
 * The other three committed editor files DO conflict: -q is load-bearing for
 * edwin.c (9 mismatches without it) and edbswap.c (18), as68 -r for
 * edcursor.c (114), and eddrwln.c breaks under this file's -W (272) while
 * this file breaks under eddrwln.c's -@asgext (489).  Below 0x110d2 nothing
 * is committed, so the file's lower end is untested; the literal pool only
 * says that winset's and the mark routines' strings run in function order
 * right up to 0x32414.
 */
#include "portab.h"

struct edwin {
	WORD ew_0;		/* +0 the edit buffer shown */
	WORD ew_top;		/* +2 */
	WORD ew_left;		/* +4 */
	WORD ew_rows;		/* +6 */
	WORD ew_cols;		/* +8 */
	WORD ew_row;		/* +10 cursor row */
	WORD ew_col;		/* +12 cursor column */
	WORD ew_14;		/* +14 the line flagged by ew_18 */
	BYTE ew_sel;		/* +16 selection shown */
	BYTE ew_17;		/* +17 redraw the whole window */
	BYTE ew_18;		/* +18 redraw line ew_14 */
	BYTE ew_curon;		/* +19 cursor block drawn */
	BYTE ew_blink;		/* +20 cursor blinking */
};

EXTERN WORD edcol();			/* 0x109f4 -- the point's display column */
EXTERN WORD edtopln();			/* 0x10a62 -- the window's top line */
EXTERN VOID edgoto();			/* 0x10b9c */
EXTERN BOOLEAN ednextl();		/* 0x10d1e */
EXTERN VOID edsetmk();			/* 0x10f62 -- save the point in marker n */
EXTERN VOID edmark();			/* 0x10fc6 -- restore the point from marker n */
EXTERN VOID eddrwln();			/* 0x12080 -- draw one window row */
EXTERN WORD edscrln();			/* 0x124f6 */
EXTERN VOID edhilit();			/* 0x12674 */
EXTERN VOID edchide();			/* 0x1285a */
EXTERN VOID edctick();			/* 0x12894 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID scrlrec();			/* 0x29a5a */

EXTERN WORD edline;			/* 0x36ba0 -- the point's line number */
EXTERN BYTE *edcur;			/* 0x36ba2 -- the point */
EXTERN struct edwin *edwin;		/* 0x36baa -- the current text window */
EXTERN BYTE *edend;			/* 0x36bae -- end of the current text */

VOID EdDisplay(all)
BYTE all;
{
	WORD row;
	WORD col;
	WORD i;

	if (!edwin)
		Error("No window in EdDisplay");
	if (all == 2) {
		if (edwin->ew_17)
			edchide(-1);
		else if (edwin->ew_18)
			edchide(edline);
		all = edwin->ew_17 = edwin->ew_18 = 0;
	}
	edsetmk(2);
	edmark(3);
	if (!all && !edwin->ew_17 && edwin->ew_18) {
		row = edwin->ew_14 - edline;
		if (row >= 0 && row < edwin->ew_rows) {
			for (i = 0; i < row; i++)
				ednextl();
			eddrwln(row, edwin->ew_cols);
		}
		edmark(3);
	}
	if (all || edwin->ew_17)
		for (row = 0; row < edwin->ew_rows; row++)
			eddrwln(row, edwin->ew_cols);
	edmark(2);
	row = edline - edtopln();
	if (row < 0 || row >= edwin->ew_rows)
		col = 0;
	else
		col = edcol();
	if (edwin->ew_row != row || edwin->ew_col != col) {
		if (edwin->ew_sel) {
			if (!all && !edwin->ew_17)
				edhilit(row, col, edwin->ew_row, edwin->ew_col);
		} else
			edchide(-1);
		edwin->ew_row = row;
		edwin->ew_col = col;
	} else
		edctick();
	edwin->ew_17 = edwin->ew_18 = 0;
}

VOID EdScroll(n, line)
WORD n, line;
{
	WORD i;

	if (!edwin)
		Error("No window in EdScroll");
	if (!n) {
		if (line == edtopln()) {
			return;
		}
		edsetmk(2);
		edgoto(line);
		edsetmk(3);
		edmark(2);
		EdDisplay((BYTE) -1);
	} else if (n < -2 || n > 2) {
		if (edscrln(n))
			EdDisplay((BYTE) -1);
	} else {
		if (!(n = edscrln(n))) {
			return;
		}
		if (edwin->ew_row - n < 0 || edwin->ew_row - n >= edwin->ew_rows)
			edchide(-1);
		else
			edwin->ew_row -= n;
		scrlrec(edwin->ew_top, edwin->ew_left,
			edwin->ew_top + edwin->ew_rows * 4,
			edwin->ew_left + edwin->ew_cols * 4 + 1,
			4000 + n * 4, 0, 1);
		edsetmk(2);
		edmark(3);
		if (n > 0) {
			i = edwin->ew_rows - n;
			while (--i >= 0)
				ednextl();
		}
		i = 0;
		while (n) {
			if (n < 0) {
				n++;
				eddrwln(i++, edwin->ew_cols);
				ednextl();
			} else {
				eddrwln(edwin->ew_rows - n, edwin->ew_cols);
				n--;
			}
		}
		edmark(2);
	}
}

WORD edclean()
{
	return edwin->ew_17 || edwin->ew_18;
}

VOID edtocol(col)
WORD col;
{
	WORD n;

	for (n = 0; edcur < edend && *edcur != '\n' && n < col; n++) {
		if (*edcur == 9 || *edcur == 1)
			n += 4 - n % 4 - 1;
		edcur++;
	}
}

VOID EdSetPoint(row, col)
WORD row, col;
{
	WORD i;

	if (!edwin)
		Error("No window in EdSetPoint");
	edmark(3);
	if (row < 0)
		row = col = 0;
	else if (row >= edwin->ew_rows) {
		row = edwin->ew_rows;
		col = 0;
	}
	for (i = 0; i < row; i++)
		ednextl();
	if (edcur < edend)
		edtocol(col);
}
