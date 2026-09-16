/*
 * MNUADD.C - add one menu to the bar, at 0x222b2.
 *
 * One function, 270 bytes, a single link a6 frame and no tail gap.  mnubar.c
 * already names it and fixes its shape: mnuadd(mnutab[*p]) inside the loop
 * that builds the bar, one descriptor pointer and nothing else.  mnunew()
 * at 0x2229e is the reset that runs before that loop, and it clears exactly
 * the two bytes this function maintains -- 0x36f44 and 0x36f45 -- which is
 * what says they are the bar's own state and not the descriptor's.
 *
 * The bar is an eight-byte-a-slot array at 0x36f46: the descriptor pointer,
 * then the slot's x and its width, both in the quarter-character units the
 * rest of the menu module uses (the 8000 bias is the same one the built-in
 * descriptor at 0x32a08 carries).  Twelve slots: at mnucnt >= 12 the function
 * reports "Too many menus" -- the string at 0x3394e -- and returns without
 * touching anything, so the braced arm is an Error() call and a return, and
 * the return is the bra at 0x222d2 to the unlk.
 *
 * Each menu is laid out immediately right of the one before: the new slot's
 * x is the previous slot's x plus the previous slot's width plus four, i.e.
 * one character of gap, and the first menu starts at 8008, two characters in
 * from the left.  Its width is four per title character plus eight, the title
 * plus a character of padding either side; strlen() is the only library call
 * in the body.  The two `+ 4' and `+ 8' stay separate adds, so they are
 * written as separate terms and not folded into the neighbouring constant.
 *
 * Bit 4 of the descriptor's flag byte is a per-menu request that propagates
 * to the bar as a whole: if any menu carries it, the bar's own flag byte at
 * 0x36f45 gets it too, and every menu dropped afterwards has its y nudged one
 * quarter-character down (8004 becomes 8005).  Because the test is against
 * the bar flag and not the descriptor's, a menu added before the one that set
 * the bit keeps the unnudged 8004 -- the asymmetry is in the original.  Bit 2
 * is set unconditionally on every descriptor that reaches the bar; 0x23068
 * and 0x230fe test it to tell a bar menu from a free-standing popup.
 *
 * mnuget.c reads the descriptor's offset 8 as mn_nline and offset 10 as
 * mn_xpos.  Offset 10 gets the slot's x here, which agrees, but offset 8 gets
 * the 8004 that the flag bit nudges by one, so it is the drop-down's y, not a
 * line count, and it is named mn_ypos below.
 *
 * Flags: the baseline plus -@idxstore and -@bopidx.  -@idxstore is the
 * eight-byte-slot store -- mnubtab[mnucnt].mb_menu = mn writes through
 * move.l 8(a6),0(a0,d0.w) where the baseline computes the address into a0
 * with ext.l/add.l/movea.l first, and it covers the two word stores as well.
 * -@bopidx is the one new shape: the right operand of the x computation is an
 * indexed word, and the original adds it straight into the accumulator with
 * add.w 6(a0,d1.w),d0 where the baseline loads it into d1 and adds register
 * to register.  -@idxreg also removes the first of those two shapes but not
 * the second, and is redundant once -@bopidx is on.  -q makes no difference
 * to this module either way.
 */
#include "portab.h"

typedef struct {
	BYTE	cnt;			/* menus on the bar */
	BYTE	flag;			/* 0x10: the bar is five units high */
} MNUSTAT;
EXTERN MNUSTAT mnustat;		/* 0x36f44 -- mnunew.c */

/* An item, eight bytes; see mnuget.c.  Only the array type is needed here. */
typedef struct {
	LONG	mi_text;			/* 0  the label */
	WORD	mi_val;				/* 4 */
	BYTE	mi_key;				/* 6  shortcut character */
	BYTE	mi_flag;			/* 7 */
} MITEM;

/* The descriptor, twenty bytes; see mnset.c and mnuget.c. */
typedef struct {
	LONG	mn_text;			/* 0  the title, measured below */
	MITEM	*mn_item;			/* 4 */
	WORD	mn_ypos;			/* 8  where the menu drops down */
	WORD	mn_xpos;			/* 10 the slot's x, copied in below */
	BYTE	mn_nitem;			/* 12 */
	BYTE	mn_flag;			/* 13 bit 4 in, bit 2 out */
	WORD	mn_ncol;			/* 14 */
	WORD	mn_high;			/* 16 */
	WORD	mn_wide;			/* 18 */
} MENU;

/* One slot of the bar, eight bytes: asl.w #3 on the menu count indexes it. */
typedef struct {
	MENU	*mb_menu;			/* 0  the descriptor as handed in */
	WORD	mb_xpos;			/* 4  quarter-characters from the left */
	WORD	mb_wide;			/* 6  quarter-characters wide */
} MBAR;

EXTERN VOID Error();			/* 0x15be4, the developer alert */
EXTERN WORD strlen();			/* 0x2fd64 */

EXTERN MBAR mnubtab[];			/* 0x36f46, twelve slots */

VOID mnuadd(mn)
MENU *mn;
{
	WORD	x;

	if (mnustat.cnt >= 12) {
		Error("Too many menus");
		return;
	}
	if (mn->mn_flag & 16)
		mnustat.flag |= 16;
	mn->mn_flag |= 4;
	mnubtab[mnustat.cnt].mb_menu = mn;
	if (mnustat.cnt)
		x = mnubtab[mnustat.cnt - 1].mb_xpos + mnubtab[mnustat.cnt - 1].mb_wide + 4;
	else
		x = 8008;
	mnubtab[mnustat.cnt].mb_xpos = x;
	mn->mn_ypos = 8004;
	if (mnustat.flag & 16)
		mn->mn_ypos++;
	mn->mn_xpos = x;
	mnubtab[mnustat.cnt].mb_wide = strlen(mn->mn_text) * 4 + 8;
	mnustat.cnt++;
}
