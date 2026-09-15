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

struct edwin {
	WORD ew_0;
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

EXTERN WORD EdInsChr();			/* 0x101a4 */
EXTERN VOID eddelc();			/* 0x1043a */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN WORD edtopln();			/* 0x10a62 */
EXTERN BOOLEAN edselon();		/* 0x10a78 */
EXTERN BOOLEAN edbol();			/* 0x10daa */
EXTERN VOID edlnbeg();			/* 0x10e28 */
EXTERN VOID edsetmk();			/* 0x10f62 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN WORD edmkpos();			/* 0x1102c */
EXTERN VOID EdScroll();			/* 0x1131a */
EXTERN VOID EdGetSPos();		/* 0x1257a */
EXTERN VOID edhilit();			/* 0x12674 */
EXTERN VOID edchide();			/* 0x1285a */
EXTERN WORD wordwid();			/* 0x12a46 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN WORD max();			/* 0x30824 */

EXTERN WORD edmaxln;			/* 0x36b22 */
EXTERN WORD edline;			/* 0x36ba0 */
EXTERN BYTE *edcur;			/* 0x36ba2 */
EXTERN struct edwin *edwin;		/* 0x36baa */
EXTERN BYTE *edend;			/* 0x36bae */
EXTERN BYTE edfilt;			/* 0x36be4 */
EXTERN BYTE edchg;			/* 0x390ba */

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

	edsetmk(2);
	EdGetSPos(&r1, &c1);
	edmark(n);
	EdGetSPos(&r2, &c2);
	edhilit(r1, c1, r2, c2);
	edmark(2);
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
	edinvsl(4);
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

	edsetmk(5);
	edlnbeg();
	if (edcur >= edend) {
		return;
	}
	while (*edcur == 1 && edbol())
		;
	col = nl = 0;
	p = 0L;
	while (edcur < edend &&
	       (*edcur != '\n' || edcur < edend - 1 && edcur[1] == 1)) {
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
		} else if (*edcur == 9 || *edcur == 1) {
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
				mk = edmkpos(2) - 1;
				eddelc();
			} else
				mk = 0;
			nl++;
			EdInsChr('\n');
			if (nl < 3) {
				EdInsChr(1);
				EdInsChr(1);
				col = 8;
			} else
				col = 0;
			p = 0L;
			if (!mk)
				edsetmk(2);
		}
	}
	edmark(5);
}

VOID eddelsl()
{
	if (edselon()) {
		edcursw(0);
		delrgn(4);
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
