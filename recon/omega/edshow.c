/*
 * EDSHOW.C - the text editor's cursor blink, selection highlight, "scroll the
 * point into view", paragraph re-wrap and field-editor mode, at
 * 0x11670..0x11ad2.
 *
 * Seven link a6 frames and no tail gap, 1122 bytes, and 24 bytes of .data at
 * 0x3245a -- "No window in EdShowPnt" -- directly after edclean's "No window
 * in EdSetPoint" at 0x32442 and before the key table at 0x32472.
 *
 *   0x11670  edblink     50  turn the cursor's blink on or off
 *   0x116a2  edinvsl    100  invert the span between mark n and the point
 *   0x11706  edcursw    126  show or hide the selection highlight
 *   0x11784  EdShowPnt  196  scroll the window so the point is visible
 *   0x11848  edwrap     566  re-wrap the paragraph at the point to 34 columns
 *   0x11a7e  eddelsl     60  delete the selection, if any
 *   0x11aba  edfmt       24  set the field editor's filter and length limit
 *
 * EDWRAP is the ID-disk description formatter.  It walks the paragraph from
 * the start of its first line, joining a line onto the one before when the
 * next word still fits in 34 columns, breaking at the last space or tab when
 * it does not, and indenting the second and third lines by two \001
 * characters (eight columns).  \001 is the editor's own continuation marker,
 * which is why the loop's while condition steps over a newline whose next
 * character is \001, and why `*edcur == 1' joins the tab case.  Mark 5 holds
 * the point across the whole rewrap, mark 2 the point within it.
 *
 * NAMES.  edblink, edcursw, EdShowPnt, eddelsl and edfmt are committed
 * spellings (edbswap.c, fspane.c/tnkpane.c, butenter.c/edcursor.c,
 * edcursor.c, idinfo.c/filesel.c/retscan.c); EdShowPnt is the binary's own,
 * from the string above.  struct edwin is committed edwin.c's, and edline,
 * edcur, edend, edfilt, edmaxln, edchg are committed spellings too.
 * COINED: edinvsl 0x116a2 (its only reference is edcursw's own jsr at
 * 0x1176e -- a private helper), edwrap 0x11848, edtopln 0x10a62 (it returns
 * edbufp->eb_mk[3].mk_line, the window's top line, behind edwin.c's own
 * lea 6(a0),a0) and edselon 0x10a78 (`edwin && edwin->ew_sel', an sne/and #1
 * predicate).
 *
 * BYTE-IDENTICAL: 1122 bytes of text, 0 masked and 0 strong mismatches, and
 * 24 bytes of data identical to the image.  Each function alone, and the
 * module, matches once in the text.
 *
 * FLAGS: the base plus -X -K -@bopidx -@leftmd and the new -@bopaddc.  -X
 * keeps `edline - edtopln()' in a register; -@bopidx is what edwin.c needed
 * for the same eb_mk[3] shape; -@leftmd keeps `4 - col % 4' evaluating its
 * constant first, exactly as in edbswap.c's wordwid.  -@bopaddc is
 * ctbop06w's body for a left operand that is addressable plus a constant --
 * `col + 1 + wordwid(edcur + 3)' -- which c168 otherwise pushed and popped;
 * OMEGA.PRG has no add.w (sp)+,Dn anywhere.
 */
#include "portab.h"
#include "commons.h"
#include "dupmode.h"
#include "edbswap.h"
#include "edcursor.h"
#include "eddisp.h"
#include "edinsdel.h"
#include "editor.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "edwin.h"
#include "prntat.h"
#include "stdlib.h"

VOID edblink(on)
BYTE on;
{
	if (edwin->ew_blink && !on)
		edchide(-1);
	edwin->ew_blink = on;
}

VOID edinvsl(n)
WORD n;
{
	WORD r1, c1, r2, c2;

	edsetmk(MK_POINT);
	EdGetSPos(&r1, &c1);
	edmark(n);
	EdGetSPos(&r2, &c2);
	edhilit(r1, c1, r2, c2);
	edmark(MK_POINT);
}

VOID edcursw(on)
BYTE on;
{
	WORD row, col;

	if (!edwin)
		return;
	if (on)
		on = (BYTE) -1;
	if (edwin->ew_sel == on)
		return;
	if (on) {
		edchide(-1);
		EdGetSPos(&row, &col);
		edwin->ew_row = row;
		edwin->ew_col = col;
	}
	edinvsl(MK_ANCHOR);
	edwin->ew_sel = on;
}

VOID EdShowPnt()
{
	WORD row;

	if (!edwin)
		Error("No window in EdShowPnt");
	row = edline - edtopln();
	if (row < -2 || row > edwin->ew_rows + 1)
		EdScroll(0, max(0, edline - (edwin->ew_rows >> 1)));
	else if (row < 1)
		EdScroll(row - 1);
	else if (row >= edwin->ew_rows - 1)
		EdScroll(row - edwin->ew_rows + 2);
}

VOID edwrap()
{
	WORD col;
	WORD nl;
	WORD mk;
	BYTE *p;

	edsetmk(MK_TEMP);
	edlnbeg();
	if (edcur >= edend) {
		return;
	}
	while (*edcur == ED_WRAP && edbol())
		;
	col = nl = 0;
	p = 0L;
	while (edcur < edend &&
	       (*edcur != '\n' || edcur < edend - 1 && edcur[1] == ED_WRAP)) {
		if (*edcur == '\n') {
			if (col + 1 + wordwid(edcur + 3) <= 34) {
				eddelc();
				EdInsChr(' ');
				col++;
				p = edcur - 1;
			} else {
				edcur++;
				edline++;
				col = 4;
				p = 0L;
				nl++;
			}
		} else if (*edcur == ' ') {
			p = edcur;
			col++;
		} else if (*edcur == 9 || *edcur == ED_WRAP) {
			p = edcur;
			col += 4 - col % 4;
		} else
			col++;
		edcur++;
		if (col > 34) {
			if (p)
				edcur = p;
			else
				edcur--;
			if (*edcur == ' ' || *edcur == 9) {
				mk = edmkpos(MK_POINT) - 1;
				eddelc();
			} else
				mk = 0;
			nl++;
			EdInsChr('\n');
			if (nl < 3) {
				EdInsChr(ED_WRAP);
				EdInsChr(ED_WRAP);
				col = 8;
			} else
				col = 0;
			p = 0L;
			if (!mk)
				edsetmk(MK_POINT);
		}
	}
	edmark(MK_TEMP);
}

VOID eddelsl()
{
	if (edselon()) {
		edcursw(0);
		delrgn(MK_ANCHOR);
		if (!edfilt) {
			edwrap();
			edchg = (BYTE) -1;
		}
	}
}

VOID edfmt(filt, len)
BYTE filt;
WORD len;
{
	edfilt = filt;
	edmaxln = len;
}
