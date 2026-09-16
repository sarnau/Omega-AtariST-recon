/*
 * CLPREC.C - the pixel-space clipped rectangle fill, at 0x1d946.
 *
 * The line drawer at 0x1d9c8 scales its two endpoints once, with scalexy(),
 * and from then on works in pixels; every piece it paints goes through here
 * rather than straight to fillrec().  All twelve references to this function
 * in the image come from that one caller, so it is the line drawer's own
 * helper: a run of pixels, or the single (y, x, y + 1, x + 1) dot the
 * Bresenham loop emits, trimmed to the clipping window and dropped outright
 * when nothing of it survives.  Passing pixels back through fillrec() is
 * safe because scalexy() leaves anything at or below 7000 alone, so its
 * second pass over an already-scaled corner is the identity.
 *
 * The four globals are the clipping window setclip() and scrrect() maintain:
 * fillrec() itself trims against them in exactly this way, and the order it
 * touches them there -- cliptop 0x39144, cliplft 0x38f86, clipbot 0x38f1e,
 * cliprgt 0x392a8 -- fixes which address is which.  What this adds is the
 * emptiness test in front of the call, which spares the two scalexy() calls,
 * the mouse hide and the plane loop for a dot that is off screen.
 *
 * Each clip test reads with the window edge on the left of the relational,
 * which is what puts the global in d0 and the parameter in the compare: the
 * other order compares the global in place and is two bytes shorter.
 *
 * Flags: -M for the register-to-register compare that goes through d0, -k for
 * the lea stack cleanup, and c068 -s -- the module has no (sp) argument slot.
 * Everything else in the baseline set is inert here.
 */
#include "portab.h"

EXTERN VOID fillrec();			/* 0x29626 -- fill a rectangle */

EXTERN WORD cliptop;			/* 0x39144 */
EXTERN WORD cliplft;			/* 0x38f86 */
EXTERN WORD clipbot;			/* 0x38f1e */
EXTERN WORD cliprgt;			/* 0x392a8 */

VOID clprec(y1, x1, y2, x2, colour)
register WORD y1;
register WORD x1;
register WORD y2;
register WORD x2;
WORD colour;
{
	if (clipbot < y2)
		y2 = clipbot;
	if (cliptop > y1)
		y1 = cliptop;
	if (cliplft > x1)
		x1 = cliplft;
	if (cliprgt < x2)
		x2 = cliprgt;
	if (y1 < y2 && x1 < x2)
		fillrec(y1, x1, y2, x2, colour);
}

/*
 * DRWLINE.C - draw a straight line between two logical points, at 0x1d9c8.
 *
 * One function, 1010 bytes, one link a6 frame and no tail gap.  The name is
 * not coined here: the committed tnkfire.c (0x20b44) already carries it, and
 * 0x20cbe -- `drwline(sy1, sx1, sy2, sx2, 1)' -- is this routine's only call
 * site in the image, which fixes the argument order as (y1, x1, y2, x2,
 * colour) with y first, the order every rectangle routine in this program
 * uses.
 *
 * Both endpoints go through scalexy() in place, exactly as fillrec() and
 * scrrect() do, so the caller passes logical coordinates and everything
 * below works in pixels.  The line itself is never drawn a pixel at a time:
 * every span is handed to the clipped rectangle filler at 0x1d946, which
 * trims (y1, x1, y2, x2) against the four clip words at 0x39144, 0x38f86,
 * 0x38f1e and 0x392a8 and calls fillrec().  A single pixel is the one-unit
 * rectangle (y, x, y + 1, x + 1); a run of pixels in one column or row is
 * one taller or wider rectangle.  That is the whole point of the routine:
 * the inner loop coalesces the consecutive pixels Bresenham puts in the same
 * column (or row) and emits them as one fill.
 *
 * The four cases:
 *   - dx == 0 is a vertical line, one rectangle from the smaller y to the
 *     larger plus one.
 *   - dy == 0 is a horizontal line, the same the other way round.  Each arm
 *     names the y (or x) of whichever endpoint it decided was the smaller,
 *     which is why the two arms read asymmetrically: y2 in one, y1 in the
 *     other, though the two are equal here.
 *   - |dy| > |dx| walks y and coalesces columns.
 *   - otherwise walks x and coalesces rows.
 * dy is computed as y1 - y2, not y2 - y1: only its magnitude is ever used,
 * and abs() (0x3080a, inside the committed minmax module) takes it straight
 * away, so the sign never reaches anything.
 *
 * The two walks are near mirror images but they do not share a single
 * variable: the steep one has its running y, its limit and its x in the
 * frame with the run's start in a register, and the shallow one has its
 * running x and the run's start in registers with the limit and the y in the
 * frame.  Two separate sets of locals, declared in that order, are the only
 * way to get that allocation, and the -12/-14/-16 then -18/-20 layout says
 * which came first.
 *
 * The error term is the textbook one: dd = 2 * <minor span>, de = 2 *
 * (<minor span> - <major span>) and err = dd - <major span>.  A span is
 * flushed only where err comes out non-negative, because that is the step
 * after which the minor coordinate moves; where it moved already the single
 * new pixel goes out on its own, since it is in a different column.
 *
 * The two tails are not symmetric, and that is in the shipped code: the
 * steep one closes its run at y, the shallow one at x + 1, so a steep line
 * drops its last pixel where a shallow one keeps it.
 *
 * clprec is the one name coined here, for 0x1d946 -- the clip-and-fill in
 * front of fillrec().  That function is another agent's target this round,
 * so treat the name as provisional; nothing about this module depends on it
 * beyond the argument order, which its own body settles.
 *
 * Flags: the baseline plus -x, -8 and -M, and -@relregm, which is new.
 *   -x   op= between a register variable and memory goes through d0:
 *        `err += dd' is move.w dd,d0 / add.w d0,d7 and not add.w dd,d7.
 *   -8   an assignment evaluates into its destination, which is what keeps
 *        `err = dd - ady' at move.w dd,d7 / sub.w ady,d7 once -x has taken
 *        the short form away from the op= that the assignment is split into.
 *        The two are the same skeleton row, so no gate can separate them --
 *        only this pair produces both shapes at once.
 *   -M   the register-to-register compare, `if (xs < xc)', goes through d0.
 *   -@relregm  the same for a register variable against a memory one; see
 *        the report.
 */


EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */

EXTERN WORD abs();			/* 0x3080a */

VOID drwline(y1, x1, y2, x2, color)
WORD	y1;
WORD	x1;
WORD	y2;
WORD	x2;
WORD	color;
{
	WORD	dx;
	WORD	dy;
	WORD	adx;
	WORD	ady;
	WORD	inc;
	WORD	y;
	WORD	ylast;
	WORD	x;
	WORD	xlast;
	WORD	yc;
	WORD	dd;
	WORD	de;
	register WORD	err;
	register WORD	xs;
	register WORD	ys;
	register WORD	xc;

	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	dx = x2 - x1;
	dy = y1 - y2;
	if (!dx) {
		if (y1 > y2)
			clprec(y2, x1, y1 + 1, x1 + 1, color);
		else
			clprec(y1, x1, y2 + 1, x1 + 1, color);
	} else if (!dy) {
		if (x2 > x1)
			clprec(y2, x1, y2 + 1, x2 + 1, color);
		else
			clprec(y1, x2, y1 + 1, x1 + 1, color);
	} else {
		adx = abs(dx);
		ady = abs(dy);
		if (ady > adx) {
			if (y1 < y2) {
				y = y1;
				x = x1;
				ylast = y2;
				if (x1 < x2)
					inc = 1;
				else
					inc = -1;
			} else {
				y = y2;
				x = x2;
				ylast = y1;
				if (x2 < x1)
					inc = 1;
				else
					inc = -1;
			}
			dd = adx * 2;
			de = (adx - ady) * 2;
			err = dd - ady;
			clprec(y, x, y + 1, x + 1, color);
			ys = y + 1;
			while (y < ylast) {
				y++;
				if (err < 0) {
					err += dd;
					if (err >= 0) {
						clprec(ys, x, y + 1, x + 1, color);
						ys = y + 1;
					}
				} else {
					x += inc;
					err += de;
					if (err >= 0) {
						clprec(y, x, y + 1, x + 1, color);
						ys = y + 1;
					}
				}
			}
			if (ys < y)
				clprec(ys, x, y, x + 1, color);
		} else {
			if (x1 < x2) {
				xc = x1;
				yc = y1;
				xlast = x2;
				if (y1 < y2)
					inc = 1;
				else
					inc = -1;
			} else {
				xc = x2;
				yc = y2;
				xlast = x1;
				if (y2 < y1)
					inc = 1;
				else
					inc = -1;
			}
			dd = ady * 2;
			de = (ady - adx) * 2;
			err = dd - adx;
			clprec(yc, xc, yc + 1, xc + 1, color);
			xs = xc + 1;
			while (xc < xlast) {
				xc++;
				if (err < 0) {
					err += dd;
					if (err >= 0) {
						clprec(yc, xs, yc + 1, xc + 1, color);
						xs = xc + 1;
					}
				} else {
					yc += inc;
					err += de;
					if (err >= 0) {
						clprec(yc, xc, yc + 1, xc + 1, color);
						xs = xc + 1;
					}
				}
			}
			if (xs < xc)
				clprec(yc, xs, yc + 1, xc + 1, color);
		}
	}
}
