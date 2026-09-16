/*
 * SLDDRAW.C - move a scroll bar's thumb, at 0x27546.
 *
 * One function.  sldset() works out where the thumb was and where it now
 * belongs -- both through sldpos(), with -1 standing for "it was nowhere,
 * do not erase" -- and hands the pair here.  Nothing to do when the two
 * agree, so that case leaves at once.
 *
 * Erasing is the awkward half.  The thumb sits at an arbitrary position
 * along the bar, but the trough behind it is a tile, so the patch painted
 * over the old thumb has to be snapped back to the tile grid, and the grid
 * depends on the screen mode.  Across the bar that is 8 wide, or 16 once
 * the display is 600 or more across, the position first being forced even;
 * the snap is (p & -8) + 4 while the thumb is still short of the bar's own
 * origin, and ((p - 5) & -8) + 4 past it, the whole thing doubled in the
 * wide mode.  Down the bar the cell is 4 rows on a 400-line display, 3 on
 * one of 300 or more -- hence the % 3 rather than a mask -- and 2 below
 * that.  A vertical bar also has an end to respect: past the row scalexy()
 * reports for sl_y + sl_len the patch is pulled back by very nearly a whole
 * logical unit, scalrel()'s 3999, so it cannot spill out of the trough.
 * The trough tile is image 62 across, 38 down.
 *
 * Drawing the new thumb is the easy half.  A vertical bar has one image,
 * 34.  A horizontal one is drawn in eight phases, 54 through 61, so that it
 * can land on any column: the phase is the position's low three bits, or,
 * on the wide display, bits 1..3 of the position with bit 0 masked out of
 * the coordinate.
 *
 * Flags: the baseline without -q, since 54 + (to & 7) evaluates the
 * constant before the mask, plus -6 for sl_y + sl_len folding the member
 * into the add, and -K for the three cmpi against the mode enquiries.
 */
#include "portab.h"

/*
 * The scroll bar, as in SLDHIT.C: only the fields this module touches are
 * named, the rest is padding of the right width, and the whole is 32 bytes.
 */
typedef struct {
	WORD	sl_pad0;
	WORD	sl_pad2;
	WORD	(*sl_func)();
	WORD	*sl_val;
	WORD	sl_pad12;
	WORD	sl_pad14;
	WORD	sl_y;				/* corner of the bar: y */
	WORD	sl_x;				/* corner of the bar: x */
	WORD	sl_pad20;
	WORD	sl_len;				/* how far the trough runs */
	WORD	sl_max;
	WORD	sl_pad26;
	BYTE	sl_flags;			/* 0x40: the bar runs across, not down */
	BYTE	sl_pad29;
	WORD	sl_pad30;
} SLIDE;

EXTERN VOID Tdraw();			/* 0x17208 -- paint resource image (grp, idx) at y, x */
EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN VOID scalrel();			/* 0x2c0ba -- logical origin + extent -> pixels */
EXTERN WORD scrhigh();			/* 0x2a01c -- screen height in pixels */
EXTERN WORD scrwide();			/* 0x2a038 -- screen width in pixels */

VOID slddraw(sb, from, to)
SLIDE *sb;
WORD from;						/* where the thumb is, or -1 for nowhere */
WORD to;						/* where it belongs */
{
	WORD y;
	WORD x;
	WORD y1;
	WORD x1;

	if (to == from) {
		return;
	}
	if (from >= 0) {
		if (sb->sl_flags & 0x40) {
			y = sb->sl_y;
			x = from;
			scalexy(0, sb->sl_x, &y1, &x1);
			if (scrwide() < 600) {
				if (x <= x1)
					x = (x & -8) + 4;
				else
					x = ((x - 5) & -8) + 4;
			} else {
				x &= -2;
				if (x <= x1)
					x = (x & -16) + 8;
				else
					x = ((x - 10) & -16) + 8;
			}
			Tdraw(y, x, 0, 62);
		} else {
			y = from;
			x = sb->sl_x;
			if (scrhigh() >= 400)
				y &= -4;
			else if (scrhigh() >= 300)
				y -= y % 3;
			else
				y &= -2;
			scalexy(sb->sl_y + sb->sl_len, 0, &y1, &x1);
			if (y >= y1)
				scalrel(y, x, 3999, 0, &y, &x);
			Tdraw(y, x, 0, 38);
		}
	}
	if (sb->sl_flags & 0x40) {
		if (scrwide() < 600)
			Tdraw(sb->sl_y, to, 0, 54 + (to & 7));
		else
			Tdraw(sb->sl_y, to & -2, 0, 54 + ((to >> 1) & 7));
	} else {
		Tdraw(to, sb->sl_x, 0, 34);
	}
}
