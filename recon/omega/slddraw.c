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
 * depends on the screen mode.  Across the bar a tile is TROUGHW (8) pixels
 * wide, or twice that once the display is 600 or more across, the position
 * first being forced even (WIDE); SNAPX(p, w) is the tile column p falls
 * in, (p & -w) + w / 2, taken at p while the thumb is still short of the
 * bar's own origin and at p - PASTX (5) past it, the whole thing doubled in
 * the wide mode.  Down the bar the cell is ROWS_400 (4) rows on a 400-line
 * display, ROWS_300 (3) on one of 300 or more -- hence the % rather than a
 * mask -- and ROWS_LOW (2) below that.  A vertical bar also has an end to
 * respect: past the row scalexy() reports for sl_y + sl_len the patch is
 * pulled back by very nearly a whole logical unit, scalrel()'s HALVES(-1),
 * so it cannot spill out of the trough.
 * The trough tile is IMG_HTROUGH across, IMG_VTROUGH down.
 *
 * Drawing the new thumb is the easy half.  A vertical bar has one image,
 * IMG_VTHUMB.  A horizontal one is drawn in IMG_NPHASE phases, so that it
 * can land on any column: IMG_PHASE() takes the position's low three bits,
 * or, on the wide display, bits 1..3 of the position with bit 0 masked out
 * of the coordinate.
 *
 * Flags: the baseline without -q, since IMG_HTHUMB + IMG_PHASE(to)
 * evaluates the constant before the mask, plus -6 for sl_y + sl_len folding
 * the member into the add, and -K for the three cmpi against the mode
 * enquiries.
 */
#include "portab.h"
#include "coords.h"
#include "dialog.h"
#include "keyget.h"
#include "scalrel.h"
#include "scrsize.h"
#include "scrwide.h"
#include "slddraw.h"
#include "slider.h"
#include "tdraw.h"
#include "tile.h"

/*
 * The trough's tile grid: across, TROUGHW pixels a tile (WIDE times that on
 * a wide display) and the snap past the origin taken PASTX back; down, the
 * rows a tile covers on a 400-line, 300-line and lower screen.
 */
#define WIDE		2
#define TROUGHW		8
#define PASTX		(TROUGHW / 2 + 1)
#define SNAPX(p, w)	(((p) & -(w)) + (w) / 2)
#define ROWS_400	4
#define ROWS_300	3
#define ROWS_LOW	2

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
					x = SNAPX(x, TROUGHW);
				else
					x = SNAPX(x - PASTX, TROUGHW);
			} else {
				x &= -WIDE;
				if (x <= x1)
					x = SNAPX(x, WIDE * TROUGHW);
				else
					x = SNAPX(x - WIDE * PASTX,
					    WIDE * TROUGHW);
			}
			Tdraw(y, x, TG_ALWAYS, IMG_HTROUGH);
		} else {
			y = from;
			x = sb->sl_x;
			if (scrhigh() >= 400)
				y &= -ROWS_400;
			else if (scrhigh() >= 300)
				y -= y % ROWS_300;
			else
				y &= -ROWS_LOW;
			scalexy(sb->sl_y + sb->sl_len, 0, &y1, &x1);
			if (y >= y1)
				scalrel(y, x, HALVES(-1), 0, &y, &x);
			Tdraw(y, x, TG_ALWAYS, IMG_VTROUGH);
		}
	}
	if (sb->sl_flags & 0x40) {
		if (scrwide() < 600)
			Tdraw(sb->sl_y, to,
			    TG_ALWAYS, IMG_HTHUMB + IMG_PHASE(to));
		else
			Tdraw(sb->sl_y, to & -WIDE, TG_ALWAYS,
			    IMG_HTHUMB + IMG_PHASE(to >> 1));
	} else {
		Tdraw(to, sb->sl_x, TG_ALWAYS, IMG_VTHUMB);
	}
}
