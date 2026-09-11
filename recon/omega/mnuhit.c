/*
 * MNUHIT.C - which item of a dropped-down menu is under a point, at 0x22bda.
 *
 * One function, 376 bytes, between the rts at 0x22bd8 and mnuidle's frame at
 * 0x22d52: a single link a6 frame, no tail gap, one external call.
 *
 * Two call sites, and together they fix the whole signature.  mnutrak (0x22d6a)
 * calls it `sel = mnuhit(mn, my, mx, &cur)' with the same descriptor it was
 * handed and the mouse position mouclik just wrote, then highlights the row
 * that comes back through the fourth argument; mnurun (0x23118) calls it
 * `Tmouse(0, mnuhit(mp, y, x, &item) ? 1 : 2)' and throws the row away,
 * wanting only "is the pointer on an item".  So: (MENU *, WORD y, WORD x,
 * WORD *row) -> WORD, and both committed files already declare it WORD.
 *
 * The point arrives in pixels and the menu is placed on the logical grid, so
 * unscale (0x2c002) is asked for the offset of the point from the menu's own
 * corner, in logical units.  It writes its two results straight back over the
 * y and x parameters, which is why every later use of them is the offset and
 * not the position -- including the final `y < 0' that distinguishes "above
 * the menu" (-1, mnutrak's cue to hand the pointer back to the bar) from
 * "past the last item" (0).
 *
 * Rows are four logical units high, or five when mn_flags carries 0x10 --
 * the same bit and the same two heights mnutrak fills with.  Dividing the
 * offset by that height gives the row; multiplying the row by it again gives
 * the row's own offset, which is what goes out through `row'.  The two
 * divisions are not written alike: /5 is a division and >> 2 a shift, and the
 * shift is what the image has -- ext.l/divs.w #5 in one arm against a bare
 * asr.w #2 in the other.  The two multiplications back are both written as
 * multiplications; c168 turns * 4 into asl.w #2 by itself, so only the
 * division needed saying by hand.
 *
 * The walk is over entries, not rows.  mi_flag bit 1 takes an entry out of
 * the menu altogether (mnuwid skips it when measuring, for the same reason),
 * so i counts entries while n counts the rows they occupy; the loop stops the
 * moment n passes the wanted row, leaving entry i - 1 as the one under the
 * pointer and i as the one-based item number to return.  Running out of
 * entries instead leaves n <= y, which is the "past the end" answer.
 *
 * mi_flag 0x81 is the other refusal: bit 0 and bit 7 together are the
 * not-pickable entries -- a rule, or a disabled line -- and they answer like
 * empty space, item 0 and no row, while still having been counted as a row on
 * the way past.
 *
 * n is one variable doing two jobs, the row counter and then the row offset,
 * which is why the `n--' before the scaling: the loop always leaves n exactly
 * one past the row it found.  `i = n = 0' is in that order and not the other:
 * the inner assignment stores first, and the image stores -2(a6) before
 * -6(a6).
 *
 * Flags: the menu group's baseline plus -@ptrscale for mn_item[i].mi_flag --
 * the entry is eight bytes and the image indexes off the item pointer with
 * ext.l/asl.l #3 and a d(An,Dn.l), where without the flag c168 scales in a
 * word, sign-extends and builds the address in an address register.  Both
 * subscripts take it.  c068 needs -c to put the single byte local at -7
 * rather than -8, exactly as mnutrak needs it for its own.
 */
#include "portab.h"

/*
 * One menu entry, eight bytes.  Only the flag byte is read here; the names
 * are mnuwid's, which reads all four.
 */
typedef struct {
	LONG	mi_fmt;				/* 0  printf format for the line */
	WORD	mi_val;				/* 4  its one argument */
	BYTE	mi_key;				/* 6  keyboard equivalent */
	BYTE	mi_flag;			/* 7  0x02: no entry at all; 0x81: not pickable */
} MITEM;

/*
 * The menu descriptor, twenty bytes.  The field names are mnutrak's, which is
 * the caller that supplies this one; the rest is padding of the right width.
 */
typedef struct {
	WORD	mn_pad0;
	WORD	mn_pad2;
	MITEM	*mn_item;			/* 4  the entries */
	WORD	mn_pad8;
	WORD	mn_x;				/* 10 logical corner: x */
	BYTE	mn_cnt;				/* 12 entries in mn_item */
	BYTE	mn_flags;			/* 13 0x10: rows are five units high, not four */
	WORD	mn_pad14;
	WORD	mn_y;				/* 16 logical corner: y */
	WORD	mn_wide;			/* 18 width in characters */
} MENU;

EXTERN VOID unscale();			/* 0x2c002 -- pixel point -> logical offset */

WORD mnuhit(mn, y, x, row)
MENU *mn;
WORD y;							/* pixel y, then the offset into the menu */
WORD x;							/* pixel x, likewise */
WORD *row;						/* out: the row's own offset, -1 for none */
{
	WORD	n;					/* rows counted, then the row's offset */
	WORD	wide;				/* the menu's width in logical units */
	WORD	i;					/* entries counted */
	BYTE	in;					/* the point is inside the menu's box */

	wide = mn->mn_wide * 4;
	unscale(mn->mn_y, mn->mn_x, y, x, &y, &x);
	in = y >= 0 && x >= 0 && x < wide;
	if (in) {
		if (mn->mn_flags & 0x10)
			y = y / 5;
		else
			y = y >> 2;
		for (i = n = 0; n <= y && i < mn->mn_cnt; i++) {
			if (!(mn->mn_item[i].mi_flag & 2))
				n++;
		}
		if (n <= y || (mn->mn_item[i - 1].mi_flag & 0x81)) {
			in = 0;
			n = -1;
		} else {
			n--;
			if (mn->mn_flags & 0x10)
				n = n * 5;
			else
				n = n * 4;
		}
	} else
		n = -1;
	*row = n;
	if (y < 0)
		return (-1);
	return (in ? i : 0);
}
