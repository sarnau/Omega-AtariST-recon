/*
 * EDDRWLN.C - the text editor's one-line renderer and its mark fix-up, at
 * 0x12080..0x12430 (944 bytes).  Two link a6 frames, no tail gap, and 4
 * bytes of .data at 0x324ac -- "%s" -- directly before edwin.c's
 * "No window in EdGetSPos" at 0x324b0.
 *
 *   0x12080  eddrwln  704  draw one window row from the point onwards
 *   0x12340  edmkadj  240  slide every mark past the point by (dpos, dline)
 *
 * EDDRWLN(row, ncols) expands the text from edcur into a 42-byte frame
 * buffer -- tab (9) and its soft twin (1) run out to the next multiple of
 * four columns -- stopping at the end of the text, at a newline, or at
 * ncols.  While it copies it records where marks 3 and 5 (edbufp->eb_mk[2]
 * and eb_mk[4], the selection's two ends, held as offsets from edbase) fall
 * in display columns.  A line that did not fit is handled two ways: a narrow
 * field (ncols < 34) just steps to the next line with ednextl(), while the
 * program editor (ncols >= 34) goes back to the line's start, re-wraps the
 * paragraph with 0x11848 and draws the row again.  Then the cursor is
 * hidden on that row, the text is printed with prntat("%s"), the rest of the
 * row is cleared with fillrec mode 1, and if the window shows a selection
 * the span between the two recorded columns is inverted with edinvr() --
 * ordered first, since either end may be the earlier one.  Finally a
 * newline at the point is consumed, advancing edline and edcur.  Its four
 * callers are EdDisplay 0x110d2 (0x111d2, 0x1120c) and EdScroll 0x1131a
 * (0x114f6, 0x11520), all passing edwin->ew_cols as ncols.
 *
 * EDMKADJ(dpos, dline) is called from every routine that changes the text:
 * EdInsChr 0x101a4, EdInsStr 0x1025e, edins 0x10336, delrgn 0x104fe and
 * copyrgn 0x1067e.  Marks 3..6 strictly after the point move by dpos and
 * dline, floored at the point with max(); mark 2 -- the text's length --
 * uses >= so it moves when it sits exactly at the point.  Mark 1 (the saved
 * point) is deliberately left alone.
 *
 * NAMES.  ednextl, edlnbeg, edinvr, edchide, prntat, fillrec, max, edbufp,
 * edline, edcur, edbase, edwin, edend and struct edbuf/edmark/edwin are the
 * committed spellings (edwin.c, edbswap.c, edcursor.c, fspane.c, prntat.c).
 * COINED: eddrwln 0x12080, edmkadj 0x12340, edwrap 0x11848 (the paragraph
 * re-wrap edbswap.c already describes at that address).
 *
 * BYTE-IDENTICAL: 944 bytes of text, 0 masked and 0 strong mismatches, and
 * 4 bytes of data identical to the image.  Each function alone, and the
 * module, matches once in the text.
 *
 * FLAGS: the base plus c068 -c and -@memarra -@scridx -@asgext -@bopauto.
 * -@bopauto is new: `p > buf', a frame array's address as the right operand
 * of a long compare, is a lea that scores SU_EASY, so ct_bopsym's row --
 * which handles a static's address the same way -- cannot reach it and c168
 * copied the address register into a data register first.  The original
 * compares against it directly: lea -50(a6),a0 / cmp.l a0,d0 at 0x1222a is
 * the only `lea d(a6),An' feeding a `cmp.l An,Dn' in OMEGA.PRG, and the
 * copy-through-a-data-register shape stands at no site at all.
 *
 * BOUNDARY with edwin.c at 0x12430: the two concatenate byte-identically,
 * text and data both, under the union of their flags.  That is weak -- the
 * pooled literals would land in this order either way.
 */
#include "portab.h"

struct edmark {
	WORD mk_pos;
	WORD mk_line;
};

struct edbuf {
	BYTE *eb_text;			/* +0 */
	WORD eb_size;			/* +4 capacity */
	struct edmark eb_mk[6];		/* +6 mark 1 is the length, 2 the point */
};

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

EXTERN BOOLEAN ednextl();		/* 0x10d1e */
EXTERN VOID edlnbeg();			/* 0x10e28 -- back to the line's start */
EXTERN VOID edwrap();			/* 0x11848 -- re-wrap the paragraph */
EXTERN VOID edinvr();			/* 0x12490 -- invert character cells */
EXTERN VOID edchide();			/* 0x1285a -- hide the cursor on a row */
EXTERN VOID prntat();			/* 0x15ba8 -- printf at a logical position */
EXTERN VOID fillrec();			/* 0x29626 -- fill a rectangle */
EXTERN WORD max();			/* 0x30824 */

EXTERN struct edbuf *edbufp;		/* 0x36b24 -- the current edit buffer */
EXTERN WORD edline;			/* 0x36ba0 -- the point's line number */
EXTERN BYTE *edcur;			/* 0x36ba2 -- the point */
EXTERN BYTE *edbase;			/* 0x36ba6 -- start of the current text */
EXTERN struct edwin *edwin;		/* 0x36baa -- the current text window */
EXTERN BYTE *edend;			/* 0x36bae -- end of the current text */

VOID
eddrwln(row, ncols)
WORD row, ncols;
{
	WORD col;
	WORD c1;
	WORD c2;
	WORD y;
	BYTE buf[42];
	BYTE *p;
	BYTE ch;
	BYTE *sel1;
	BYTE *sel2;

	p = buf;
	sel1 = edbase + edbufp->eb_mk[2].mk_pos;
	sel2 = edbase + edbufp->eb_mk[4].mk_pos;
	col = c1 = c2 = 0;
	ch = 0;
	while ((BYTE) -1) {
		if (edcur == sel1)
			c1 = col;
		if (edcur == sel2)
			c2 = col;
		if (edcur >= edend || (ch = *edcur) == '\n' || col >= ncols) {
			break;
		}
		edcur++;
		if (ch == 9 || ch == 1) {
			do {
				*p++ = ' ';
				col++;
			} while (col % 4 != 0 && col < ncols);
		} else {
			*p++ = ch;
			col++;
		}
	}
	*p = 0;
	if (edcur < edend && ch != '\n') {
		if (ncols < 34) {
			if (edcur < sel1)
				c1 = ncols;
			if (edcur < sel2)
				c2 = ncols;
			ednextl();
		} else {
			edlnbeg();
			edwrap();
			eddrwln(row, ncols);
			return;
		}
	}
	y = edwin->ew_top + (row << 2);
	edchide(row);
	if (p > buf)
		prntat(y, edwin->ew_left, -2, "%s", buf);
	if (col < ncols)
		fillrec(y, edwin->ew_left + (col << 2), y + 4,
			edwin->ew_left + (ncols << 2), 1);
	if (edwin->ew_sel) {
		if (edcur < sel1)
			c1 = ncols;
		if (edcur < sel2)
			c2 = ncols;
		if (c1 != c2) {
			if (c1 > c2) {
				col = c1;
				c1 = c2;
				c2 = col;
			}
			edinvr(row, c1, row + 1, c2);
		}
	}
	if (edcur < edend && ch == '\n') {
		edline++;
		edcur++;
	}
}

VOID
edmkadj(dpos, dline)
WORD dpos, dline;
{
	struct edmark *m;
	WORD i;
	WORD pos;

	pos = edcur - edbase;
	for (i = 2, m = &edbufp->eb_mk[2]; i < 6; i++, m++)
		if (m->mk_pos > pos) {
			m->mk_pos = max(m->mk_pos + dpos, pos);
			m->mk_line = max(m->mk_line + dline, edline);
		}
	m = &edbufp->eb_mk[1];
	if (m->mk_pos >= pos) {
		m->mk_pos = max(m->mk_pos + dpos, pos);
		m->mk_line = max(m->mk_line + dline, edline);
	}
}
