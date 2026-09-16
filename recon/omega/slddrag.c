/*
 * SLDDRAG.C - drag a scroll bar's thumb, at 0x27aa8.
 *
 * One function, the last of the widget family that begins with sldpos().
 * The bar's click handler comes here having seen the press land on the
 * thumb, and passes the grab offset -- the thumb's own pixel less the
 * pointer's, so that adding it back to the pointer keeps the thumb where
 * it was caught.
 *
 * Two rectangles are worked out first, and which axis they belong to is
 * sl_flags & 0x40 as everywhere else in the family.  y1/x1..y2/x2 is the
 * slop rectangle: the bar grown by 8 before and 14 after across, 20 before
 * and 20 after along, and the pointer leaving it puts the thumb back where
 * the drag started rather than ending the drag.  lo..hi is the travel, the
 * bar's own two ends in pixels.  The fifth scalexy() is inert -- it puts
 * the pixel of logical 0 in pos, which the loop overwrites before reading.
 *
 * home is where the thumb was, cur is where it is drawn now.  Every round
 * of the loop reads the pointer, works out where the thumb should be --
 * clamped to the travel by min() and max() -- and moves it there if that is
 * somewhere else.  msclick() returns TRUE when the button comes up, and
 * that ends the loop.
 *
 * A drag that ends where it started has changed nothing and says so.
 * Otherwise the thumb's pixel is turned back into a value, the inverse of
 * what sldpos() does on the way out: (max - 1) * (pos - lo), rounded by
 * half the travel before the divide.  The bar's callback then runs with a
 * step of 0, since nothing stepped -- the value is already written -- and
 * it is free to move the value again, so the thumb is redrawn wherever
 * sldpos() now puts it.
 *
 * Flags: the baseline plus -0 for the long helpers called with a word right
 * operand, -6 for the member folding into the add, -7 for the pointer
 * difference the (WORD) cast throws away, and -@helpvh (new, see below);
 * c068 needs -c to put the single byte local at -29 rather than -30.
 * -1 is inert here: the byte return needs no help from it.
 *
 * -@helpvh is this module's own.  ctbop12wm evaluates the long left operand
 * and pushes it before it touches the word right operand, which is what
 * sldpos()'s own multiply gets; but here the right operand is a subtraction
 * and the original computes it into d1 first, exactly as the divide's
 * ctbop12wd does -- and the divide two lines below renders with no help at
 * all.  The flag adds that row, gated on a right operand that is not
 * addressable, so sldpos() keeps ctbop12wm.
 */
#include "portab.h"

/*
 * The scroll bar, as in sldhit.c: only the fields this module touches are
 * named, the rest is padding of the right width, 32 bytes in all.
 */
typedef struct {
	WORD	sl_pad0;
	WORD	sl_pad2;
	WORD	(*sl_func)();		/* run when the value changes, may be NULL */
	WORD	*sl_val;			/* the value the bar shows */
	WORD	sl_pad12;
	WORD	sl_pad14;
	WORD	sl_y;				/* logical corner: y */
	WORD	sl_x;				/* logical corner: x */
	WORD	sl_pad20;
	WORD	sl_len;				/* how far the trough runs */
	WORD	sl_max;				/* one past the largest legal value */
	WORD	sl_pad26;
	BYTE	sl_flags;			/* 0x40: the bar runs across, not down */
	BYTE	sl_pad29;
	WORD	sl_pad30;
} SLIDE;

EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN WORD sldpos();			/* 0x27444 -- thumb pixel for a value */
EXTERN VOID slddraw();			/* 0x27546 -- erase the thumb at one pixel, paint another */
EXTERN BYTE msclick();			/* 0x1c98e -- mouse position; TRUE when the click ends */
EXTERN WORD min();			/* 0x30840 */
EXTERN WORD max();			/* 0x30824 */

/*
 * A slider is a dialog item: SLIDE is its view of the 32-byte struct dlgitem
 * (dlgradio.c), and the bar's index is its distance from the item array.
 * Only the size matters here.
 */
struct dlgitem {
	BYTE	di_bytes[32];
};

EXTERN struct dlgitem *dlgbase;		/* 0x390d6 -- the dialog item array */

BYTE slddrag(sb, off)
SLIDE *sb;
WORD off;						/* thumb pixel less pointer pixel, at the grab */
{
	LONG n;
	WORD y1;
	WORD x1;
	WORD y2;
	WORD x2;
	WORD home;
	WORD pos;
	WORD cur;
	WORD v;
	WORD lo;
	WORD hi;
	WORD my;
	WORD mx;
	BYTE hit;

	if (sb->sl_flags & 0x40) {
		scalexy(sb->sl_y - 8, sb->sl_x - 20, &y1, &x1);
		scalexy(sb->sl_y + 14, sb->sl_x + sb->sl_len + 20, &y2, &x2);
		scalexy(0, sb->sl_x, &v, &lo);
		scalexy(0, sb->sl_x + sb->sl_len, &v, &hi);
		scalexy(sb->sl_y, 0, &v, &pos);
	} else {
		scalexy(sb->sl_y - 20, sb->sl_x - 8, &y1, &x1);
		scalexy(sb->sl_y + sb->sl_len + 20, sb->sl_x + 14, &y2, &x2);
		scalexy(sb->sl_y, 0, &lo, &v);
		scalexy(sb->sl_y + sb->sl_len, 0, &hi, &v);
		scalexy(0, sb->sl_x + 2, &pos, &v);
	}
	home = cur = sldpos(sb, *sb->sl_val);
	do {
		hit = msclick(&my, &mx);
		if (my < y1 || my >= y2 || mx < x1 || mx >= x2)
			pos = home;
		else {
			pos = (sb->sl_flags & 0x40) ? mx : my;
			pos = max(lo, min(hi, pos + off));
		}
		if (pos != cur) {
			slddraw(sb, cur, pos);
			cur = pos;
		}
	} while (!hit);
	if (pos != home) {
		n = sb->sl_max - 1;
		n = n * (LONG) (pos - lo);
		n += (hi - lo) >> 1;
		n = n / (LONG) (hi - lo);
		*sb->sl_val = n;
		if (sb->sl_func)
			(*sb->sl_func)((WORD) (sb - (SLIDE *) dlgbase), 0);
		if ((cur = sldpos(sb, *sb->sl_val)) != pos)
			slddraw(sb, pos, cur);
		return ((BYTE) -1);
	}
	return (0);
}
