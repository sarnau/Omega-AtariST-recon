/*
 * MNUTRAK.C - follow the mouse down a dropped-down menu, at 0x22d6a.
 *
 * The bar tracker at 0x22418 drops a menu open and comes here with it; the
 * item this returns is folded into (menu + 1) << 8 | item at 0x22628.  The
 * loop runs until the button comes up or the pointer leaves the menu through
 * the top, which is the bar tracker's cue to take the pointer back and
 * perhaps drop a different menu.
 *
 * mnuhit() is the hit test at 0x22bda: it unscales the pointer against the
 * menu's corner, counts down the items skipping the separators, and returns
 * the item number -- 0 for none, -1 when the pointer is above the menu
 * altogether -- writing the row's own offset, in logical units, through its
 * last argument.  That offset is what this module highlights, so the row and
 * not the item number is what is remembered from one round to the next: two
 * different item numbers never share a row, and the row is what the fill
 * needs anyway.
 *
 * The highlight is an exclusive-or fill, so moving it is two fills: the new
 * row on, the old row off, and nothing at all when the row has not changed.
 * -1 in last is "no row", and the first round always paints.
 *
 * The corner goes in twice, in two different forms.  y2/x2 are logical, the
 * coordinates fillrec() expects; y1/x1 are run through scalexy() here and go
 * in as pixels, which works because scalexy() is the identity below 1000 and
 * fillrec()'s own call on them is then a no-op.  The detour buys the one
 * thing the logical grid cannot say: on a tall screen the row starts one or
 * two pixels lower than the grid puts it, so the pixel is nudged by hand.
 * The same 0x10 bit makes a row five logical units high rather than four.
 *
 * ind is an inset that is never anything but zero -- it is added to the left
 * edge and taken off the right, so the highlight would sit inside the menu's
 * box by that much if it were ever set.
 *
 * dohook() at 0x22d52 is the menu system's own per-poll hook: a call through
 * a pointer at 0x3398a, which sits in the data between this module's string
 * literals and is never written, so it is NULL in the shipped game.  The bar
 * tracker calls it too, from its own idle path at 0x22670.
 *
 * Flags: the baseline plus -K for cmpi.w against a register (the screen
 * height out of scrhigh()) and -Q for the ?: that is an argument on its own
 * -- without it the two halves are pushed straight onto the stack instead of
 * being built in d0 first.  c068 needs -c to put the single byte local at
 * -17 rather than -18.
 */
#include "portab.h"

/*
 * A dropped-down menu.  Only the fields this module touches are named; the
 * rest is padding of the right width.  mn_x is written by the bar tracker
 * just before the drop, which is why the menu carries it at all.
 */
typedef struct {
	WORD	mn_pad0;
	WORD	mn_pad2;
	LONG	mn_item;			/* the items, eight bytes each */
	WORD	mn_pad8;
	WORD	mn_x;				/* logical corner: x */
	BYTE	mn_cnt;				/* items in mn_item */
	BYTE	mn_flags;			/* 0x10: rows are five units high, not four */
	WORD	mn_pad14;
	WORD	mn_y;				/* logical corner: y */
	WORD	mn_wide;			/* width in characters */
} MENU;

EXTERN BYTE mouclik();			/* 0x2ba7e -- mouse position; TRUE when the click ends */
EXTERN WORD mnuhit();			/* 0x22bda -- item under the pointer, and its row */
EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN WORD scrhigh();			/* 0x2a01c -- screen height in pixels */
EXTERN VOID fillrec();			/* 0x29626 -- clipped rectangle fill */
EXTERN VOID Tmouse();			/* 0x17970 -- pick the pointer's shape */
EXTERN VOID dohook();			/* 0x22d52 -- the menu system's per-poll hook */

WORD mnutrak(mn)
MENU *mn;
{
	WORD y0;					/* the menu's top, in logical units */
	WORD wide;					/* mn_wide, likewise */
	WORD cur;					/* the row under the pointer now */
	WORD sel;					/* the item under the pointer now */
	WORD my;
	WORD mx;
	WORD last;					/* the row the highlight is on */
	WORD ind;					/* inset, always zero */
	BYTE hit;					/* the button has come up */

	y0 = mn->mn_y;
	wide = mn->mn_wide * 4;
	last = -1;
	ind = 0;
	do {
		hit = mouclik(&my, &mx);
		sel = mnuhit(mn, my, mx, &cur);
		if (cur != last) {
			if (cur >= 0) {
				scalexy(y0 + cur, mn->mn_x + ind, &my, &mx);
				if (mn->mn_flags & 0x10) {
					if (scrhigh() >= 300)
						my++;
					my++;
				}
				fillrec(my, mx, y0 + cur + ((mn->mn_flags & 0x10) ? 5 : 4),
					mn->mn_x + wide - ind, 129);
			}
			if (last >= 0) {
				scalexy(y0 + last, mn->mn_x + ind, &my, &mx);
				if (mn->mn_flags & 0x10) {
					if (scrhigh() >= 300)
						my++;
					my++;
				}
				fillrec(my, mx, y0 + last + ((mn->mn_flags & 0x10) ? 5 : 4),
					mn->mn_x + wide - ind, 129);
			}
			last = cur;
		}
		Tmouse(0, sel ? 1 : 2);
		dohook();
	} while (!hit && sel >= 0);
	if (hit && sel < 0)
		sel = 0;
	return (sel);
}
