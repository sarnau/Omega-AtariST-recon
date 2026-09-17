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
#include "colours.h"
#include "coords.h"
#include "dialog.h"
#include "dupmode.h"
#include "edcursor.h"
#include "eddrwln.h"
#include "editor.h"
#include "edmarks.h"
#include "edshow.h"
#include "edwin.h"
#include "fillrec.h"
#include "prntat.h"
#include "stdlib.h"
#include "txtprnt.h"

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
	sel1 = edbase + edbufp->eb_mk[MK_POINT].mk_pos;
	sel2 = edbase + edbufp->eb_mk[MK_ANCHOR].mk_pos;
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
		if (ch == 9 || ch == ED_WRAP) {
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
	y = edwin->ew_top + (row << CHRSH);
	edchide(row);
	if (p > buf)
		prntat(y, edwin->ew_left, TX_INVERSE, "%s", buf);
	if (col < ncols)
		fillrec(y, edwin->ew_left + (col << CHRSH), y + CHR,
			edwin->ew_left + (ncols << CHRSH), CLR_WHITE);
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
	for (i = 2, m = &edbufp->eb_mk[MK_POINT]; i < 6; i++, m++)
		if (m->mk_pos > pos) {
			m->mk_pos = max(m->mk_pos + dpos, pos);
			m->mk_line = max(m->mk_line + dline, edline);
		}
	m = &edbufp->eb_mk[MK_END];
	if (m->mk_pos >= pos) {
		m->mk_pos = max(m->mk_pos + dpos, pos);
		m->mk_line = max(m->mk_line + dline, edline);
	}
}
