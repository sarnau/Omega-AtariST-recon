/*
 * MNUBKEY.C - offer a keystroke to the whole menu bar, at 0x223c0.
 *
 * One function, 88 bytes, one link a6 frame and no tail gap, between the rts
 * at 0x223be and the frame at 0x22418.
 *
 * The name is coined.  Nothing in the image attests it, but the module's own
 * strings attest the lower-case mnu prefix, and this is the bar-wide sibling
 * of mnukey exactly as mnubdrw (0x22682) is the bar-wide sibling of mnudraw:
 * mnukey takes one menu descriptor, this takes the bar.
 *
 * There is one call site, 0x228e0, inside the dialog class procedure at
 * 0x22860, and it is that procedure's message-5 arm -- the keystroke.  Its
 * message-3 arm four bytes earlier calls 0x22418 the same way with the mouse
 * position, and both stash the answer in the word at 0x36fa6 that the little
 * reader at 0x2293a takes and clears.  So the two are the keyboard and mouse
 * halves of one selection, and they share an answer encoding: menu number in
 * the high byte, one-based item in the low byte, zero for nothing picked.
 *
 * The bar is the eight-byte-a-slot array mnuadd (0x222b2) fills at 0x36f46,
 * with the slot count in the byte at 0x36f44 that mnunew (0x2229e) clears.
 * Only the descriptor pointer at slot offset 0 is wanted here; the two words
 * behind it are the placed x and the width the mouse half at 0x22418 reads
 * at offsets 4 and 6.
 *
 * The scan runs right to left -- i starts at the count and the loop test is
 * the pre-decrement -- so the rightmost menu gets first refusal on a stroke.
 * mnukey answers 0 for "Esc, leave the menu" and -1 for "no match", and only
 * a strictly positive answer is an item, which is why the test is > 0 and
 * why 0 falls through to the next menu rather than ending the scan.
 *
 * The menu number put in the high byte is i + 1, one-based, the same
 * numbering mnubar (0x237a8) uses when it hands i + 1 to mnuqry and mnuitms.
 *
 * BYTE-IDENTICAL: 88 bytes, 0 unmasked mismatches.  Flags: the menu group's
 * baseline plus -M, which is also what mnurun needs -- both the `item = ...'
 * test and the loop's own test are made on the register, tst.w d0, not in
 * place on the frame slot.  Of the baseline only -p is load-bearing here;
 * dropping any of the other eighteen one at a time changes nothing.
 */
#include "portab.h"

typedef struct {
	BYTE	cnt;			/* menus on the bar */
	BYTE	flag;			/* 0x10: the bar is five units high */
} MNUSTAT;
EXTERN MNUSTAT mnustat;		/* 0x36f44 -- mnunew.c */

EXTERN WORD mnukey();			/* 0x23064 -- offer the stroke to one menu */

/*
 * One slot of the menu bar, eight bytes.
 */
typedef struct {
	BYTE	*mb_menu;			/* the menu descriptor */
	WORD	mb_x;				/* its left edge on the bar */
	WORD	mb_wid;				/* and its width */
} MBAR;

EXTERN MBAR mnubtab[];			/* 0x36f46 -- the bar itself */

WORD mnubkey(key)
WORD key;
{
	WORD	i;
	WORD	item;

	i = mnustat.cnt;
	while (--i >= 0) {
		if ((item = mnukey(mnubtab[i].mb_menu, key)) > 0)
			return (((i + 1) << 8) + item);
	}
	return (0);
}
