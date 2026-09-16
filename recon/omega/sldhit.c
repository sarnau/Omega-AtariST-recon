/*
 * SBTRACK.C - the scroll bar's press-and-hold tracker, at 0x277fc.
 *
 * One function.  Every scroll bar part that repeats while the button is held
 * comes here: the two arrow buttons, which pass the resource image they were
 * drawn with, and the two trough halves, which pass -1 because they have no
 * image of their own.  step is what the part means -- -1/+1 for an arrow,
 * -2/+2 for a page -- and is handed straight to the bar's callback.
 *
 * The hot rectangle is worked out once.  An arrow's comes from the image:
 * Tdraw() paints the pressed frame (img + 1) and Trect() reports where it
 * landed.  A trough half has no image, so the rectangle is the bar's own
 * strip -- six logical units across the bar and from y to x along it, with
 * sl_flags & 0x40 saying which axis that is.
 *
 * Then the loop.  in is the latched "pointer is still on the part" state and
 * starts TRUE, because the caller only arrives here having seen the press;
 * hit is what the pointer says this time round.  A change between them
 * repaints an arrow in the other frame -- img + 1 pressed, img released --
 * and a trough half, having no image, simply stops repeating.  While in
 * holds, the callback is run every 7 timrd() ticks and the new thumb
 * position is drawn.
 *
 * A trough half also has to give ground: once the thumb has moved under the
 * pointer the part must stop, so the edge the thumb approaches is pulled in
 * to the thumb's new pixel on every repeat.  scalrel() converts the thumb
 * coordinate on the active axis; the other axis is a don't-care, and gets &v
 * -- the same variable the coordinate came out of -- as its destination.
 *
 * The answer is in, so the caller learns whether the button came up on the
 * part or away from it.
 *
 * Flags: the baseline plus -N, for the ?: whose (BYTE) -1 arm has to agree
 * with its int sibling, and -1, because the BYTE answer is returned as a
 * byte and widened by the caller.  c068 needs -c: in and hit are adjacent
 * bytes at -19 and -20, not a word apart.
 */
#include "portab.h"

/*
 * The scroll bar.  Only the five fields this module touches are named; the
 * rest is padding of the right width, and the whole is 32 bytes, which is
 * what the pointer difference below divides by.
 */
typedef struct {
	WORD	sl_pad0;
	WORD	sl_pad2;
	WORD	(*sl_func)();		/* stepped by sldhit, may be NULL */
	WORD	*sl_val;			/* the value the bar shows */
	WORD	sl_pad12;
	WORD	sl_pad14;
	WORD	sl_y;				/* logical corner: y */
	WORD	sl_x;				/* logical corner: x */
	WORD	sl_pad20;
	WORD	sl_len;
	WORD	sl_max;
	WORD	sl_pad26;
	BYTE	sl_flags;			/* 0x40: the bar runs across, not down */
	BYTE	sl_pad29;
	WORD	sl_pad30;
} SLIDE;

EXTERN VOID Tdraw();			/* 0x17208 -- paint resource image (grp, idx) at y, x */
EXTERN VOID Trect();			/* 0x1764e -- where that image would land, in pixels */
EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN VOID scalrel();			/* 0x2c0ba -- logical origin + extent -> pixels */
EXTERN LONG timrd();			/* 0x2b094 -- the 200 Hz clock, scaled */
EXTERN WORD sldpos();			/* 0x27444 -- thumb pixel for a value */
EXTERN VOID sldset();			/* 0x27762 -- clamp the value and redraw the thumb */
EXTERN BYTE msclick();			/* 0x1c98e -- mouse position; TRUE when the click ends */

/*
 * A slider is a dialog item: SLIDE is its view of the 32-byte struct dlgitem
 * (dlgradio.c), and the bar's index is its distance from the item array.
 * Only the size matters here.
 */
struct dlgitem {
	BYTE	di_bytes[32];
};

EXTERN struct dlgitem *dlgbase;		/* 0x390d6 -- the dialog item array */

BYTE sldhit(sb, y, x, img, step)
SLIDE *sb;
WORD y;
WORD x;
WORD img;
WORD step;
{
	LONG t;
	WORD v;
	WORD my;
	WORD mx;
	WORD y1;
	WORD x1;
	WORD y2;
	WORD x2;
	BYTE in;
	BYTE hit;

	in = -1;
	if (img >= 0) {
		Tdraw(y, x, 0, img + 1);
		Trect(y, x, 0, img, &y1, &x1, &y2, &x2);
	} else if (sb->sl_flags & 0x40) {
		scalexy(sb->sl_y, y, &y1, &x1);
		scalexy(sb->sl_y + 6, x, &y2, &x2);
	} else {
		scalexy(y, sb->sl_x, &y1, &x1);
		scalexy(x, sb->sl_x + 6, &y2, &x2);
	}
	t = timrd();
	my = y1;
	mx = x1;
	do {
		hit = (y1 <= my && my < y2 && x1 <= mx && mx < x2) ? (BYTE) -1 : 0;
		if (in != hit) {
			in = hit;
			if (img >= 0)
				Tdraw(y, x, 0, img + (in ? 1 : 0));
		}
		if (in && t <= timrd()) {
			t = timrd() + 7;
			v = *sb->sl_val;
			if (sb->sl_func)
				(*sb->sl_func)((WORD) (sb - (SLIDE *) dlgbase), step);
			sldset(sb, v);
			if (img < 0) {
				v = sldpos(sb, *sb->sl_val);
				if (sb->sl_flags & 0x40) {
					if (step < 0)
						x2 = v;
					else
						scalrel(0, v, 0, 4004, &v, &x1);
				} else {
					if (step < 0)
						y2 = v;
					else
						scalrel(v, 0, 4004, 0, &y1, &v);
				}
			}
		}
	} while (!msclick(&my, &mx));
	if (in && img >= 0)
		Tdraw(y, x, 0, img);
	return (in);
}
