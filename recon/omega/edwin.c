/*
 * EDWIN.C - the text editor's line counting, cell inversion, window-top
 * scroll, screen position of the point and redraw flags, at
 * 0x12430..0x12674 (580 bytes).  Five link a6 frames, no tail gap, and one
 * string in .data at 0x324b0, "No window in EdGetSPos".
 *
 *   0x12430  ednlcnt    96  count the newlines in (s, n) with memchr
 *   0x12490  edinvr    102  fillrec mode 129 over character cells (r1,c1)..(r2,c2)
 *   0x124f6  edscrln   132  move the window-top mark 3 by n lines; lines moved
 *   0x1257a  EdGetSPos 156  the point's (row, col) in the window
 *   0x12616  eddirty    94  flag the current line, or the whole window, for redraw
 *
 * THE BUFFER at edbufp: six (position, line) marks from +6 -- edmkpos
 * 0x1102c reads mk_pos at 6(a0,d1.w) behind the same lea.  Mark 3 is the
 * window's top line.
 *
 * NAMES.  EdGetSPos is the binary's own ("No window in EdGetSPos").  edinvr,
 * edwin and struct edwin are committed edcursor.c's; edmkpos is committed
 * imprint.c's; ednextl, edbol, edsetmk and edmark are committed fspane.c's.
 * COINED: ednlcnt, edscrln, eddirty, edcol (0x109f4), edlnbeg (0x10e28),
 * edbufp (0x36b24), edline (0x36ba0).
 *
 * FLAGS: the base plus -@leaidx -@bopidx -@right.  No committed module
 * combined -@leaidx with -@bopidx, and c168 got EdGetSPos's
 * `edbufp->eb_mk[3].mk_line' wrong three ways; all three fixes act only
 * when both flags are on:
 *   - ct_bopidx took the member's +6 for a subscript (move #6,d1 then
 *     sub 14(a0,d1.w)); it now leas the member and uses a displacement;
 *   - canon folds the subscript and the field into one displacement,
 *     12 + 2 = 14 on top of lea 6(a0),a0;
 *   - -@right no longer hoists that shape when it is the right operand, so
 *     the compare evaluates its hard side first and the subtract does not.
 *
 * BOUNDARY with edcursor.c at 0x12674: the two concatenate byte-identically
 * under the union of their flags, and this file's one literal sits directly
 * before edcursor's in .data.  That is weak evidence -- the callers of
 * edinvr and EdGetSPos are spread across the editor -- so they stay two
 * files until something stronger turns up.
 */
#include "portab.h"
#include "colours.h"
#include "coords.h"
#include "dupmode.h"
#include "editor.h"
#include "edmarks.h"
#include "edsel.h"
#include "edwin.h"
#include "fillrec.h"
#include "prntat.h"
#include "string.h"

WORD ednlcnt(s, n)
BYTE *s;
WORD n;
{
	WORD cnt;
	WORD i;

	cnt = i = 0;
	while ((BYTE) -1) {
		i = memchr(s, n, 10);
		if (i < n) {
			cnt++;
			i++;
			s += i;
			n -= i;
		} else
			break;
	}
	return cnt;
}

VOID edinvr(r1, c1, r2, c2)
WORD r1, c1, r2, c2;
{
	fillrec(edwin->ew_top + (r1 << CHRSH), edwin->ew_left + (c1 << CHRSH),
		edwin->ew_top + (r2 << CHRSH), edwin->ew_left + (c2 << CHRSH),
		CLR_INVERT);
}

WORD edscrln(n)
WORD n;
{
	WORD moved;

	moved = n;
	edsetmk(MK_POINT);
	edmark(MK_TOP);
	for (; n < 0; n++)
		if (!edbol()) {
			moved -= n;
			break;
		}
	for (; n > 0; n--)
		if (!ednextl()) {
			edlnbeg();
			moved -= n;
			break;
		}
	edsetmk(MK_TOP);
	edmark(MK_POINT);
	return moved;
}

VOID EdGetSPos(row, col)
WORD *row, *col;
{
	if (!edwin)
		Error("No window in EdGetSPos");
	if (edmkpos(MK_TOP) > 0) {
		*row = 0;
		*col = 0;
	} else if (edline >= edbufp->eb_mk[MK_TOP].mk_line + edwin->ew_rows) {
		*row = edwin->ew_rows;
		*col = 0;
	} else {
		*row = edline - edbufp->eb_mk[MK_TOP].mk_line;
		*col = edcol();
	}
}

VOID eddirty(all)
WORD all;
{
	if (!edwin) {
		return;
	}
	if (all || (edwin->ew_18 && edwin->ew_14 != edline))
		edwin->ew_17 = -1;
	else {
		edwin->ew_18 = -1;
		edwin->ew_14 = edline;
	}
}
