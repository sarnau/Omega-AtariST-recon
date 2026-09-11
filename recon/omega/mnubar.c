/*
 * MNUBAR.C - build the menu bar, at 0x237a8.
 *
 * One function, 138 bytes, the whole span between the rts at 0x237a6 and the
 * frame at 0x23832 (dokey).  Varargs, and called that way: teamsel.c and
 * simset.c both write mnubar(2, 0, 5) -- a count and then that many menu
 * numbers.  The list is walked with a pointer at &n + 1 rather than named
 * parameters, which is this compiler's whole varargs mechanism (parse.c and
 * ctrline.c use the same &x + 1 on their format string).
 *
 * Each number indexes mnutab, the table of menu descriptors at 0x33b5c --
 * sixteen longs, one per menu, pointing into the descriptor block at
 * 0x339fc..0x343ac.  mnuadd (0x222b2) installs the descriptor in the live
 * menu array at 0x36f46, eight bytes a slot, and complains "Too many menus"
 * past twelve.
 *
 * Menu 0 is the one whose items are left as the descriptor set them; every
 * other menu has all of its items enabled as it goes up, which is what the
 * two library calls in the body do together: mnuqry(i + 1, 0, 36) reads the
 * descriptor's item count (the byte at +12, message 36 of the getter at
 * 0x23348) and mnuitms then sends message 24 -- fixmenu.c's "enable", against
 * the 16 it uses to grey an item -- to items 1 through that count.  The menus
 * are one-based to both calls, hence the i + 1 in each.
 *
 * -V, and that one flag is the whole difference from the baseline: without it
 * `p = &n + 1' folds the 2 into the lea and the module comes out 134 bytes.
 * The frame address has to stay unfolded here -- lea 8(a6),a0, move.l a0,d0,
 * addq.l #2,d0 -- which is the shape -V exists for.
 */
#include "portab.h"

EXTERN VOID mnunew();			/* 0x2229e -- start an empty menu bar */
EXTERN VOID mnuadd();			/* 0x222b2 -- "Too many menus" */
EXTERN VOID mnuitms();			/* 0x22778 -- one message to a run of items */
EXTERN WORD mnuqry();			/* 0x227ae -- "Invalid menu num (%d)", reads back */
EXTERN VOID mnubdrw();			/* 0x22682 -- paint the assembled bar */

EXTERN BYTE *mnutab[];			/* 0x33b5c -- menu number to descriptor */

VOID mnubar(n)
WORD n;
{
	WORD	i;
	WORD	*p;

	p = &n + 1;
	mnunew();
	for (i = 0; i < n; i++) {
		mnuadd(mnutab[*p]);
		if (*p != 0)
			mnuitms(i + 1, 1, mnuqry(i + 1, 0, 36), 24);
		p++;
	}
	mnubdrw();
}
