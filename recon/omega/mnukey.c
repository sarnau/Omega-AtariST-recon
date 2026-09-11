/*
 * MNUKEY.C - offering a keystroke to a menu, at 0x23064.
 *
 * One function, 180 bytes, a single link a6 frame and no tail gap, between
 * the rts at 0x23062 and the frame at 0x23118.
 *
 * It is the keyboard half of the pop-up menu the 0x22954 painter draws and
 * the 0x22bda tracker follows: the same 8-byte entry array off +4, the same
 * entry count in the byte at +12 and the same flag byte at +13, and the same
 * `moveb d(a0,d0.l)' entry fetch those two use at 0x22c90 and 0x22cdc.  The
 * answer is the one-based entry number, 0 for "the user asked to leave" and
 * -1 for "nothing here matches".
 *
 * mi_key is a shortcut letter, not an attribute: a lower-case letter is
 * matched by the plain key, and an upper-case one by that letter's control
 * code, which is what the & 31 makes of it.  The keystroke is folded down
 * with tolower() before the compare, so the plain match ignores case.  An
 * entry whose mi_key is zero can never be picked.  The same byte is handed
 * to the line painter at 0x22aee, which is how the shortcut gets marked in
 * the drawn menu.
 *
 * Bit 2 of mn_flag is the placed/pop-up bit the dialog item's class
 * procedure at 0x270ac sets when it parks the menu.  While it is clear the
 * menu owns the whole keyboard: ESC and ` leave it, and a key that matches
 * nothing is answered with the failure tone at 0x1584a.  A placed menu does
 * neither -- the dialog around it decides what an unclaimed key means.
 *
 * BYTE-IDENTICAL: 180 bytes, 0 unmasked mismatches.  Flags: the baseline
 * plus -@ptrscale, which is new; see the report.  Of the baseline, -p, -v,
 * -C and -B are load-bearing here and the rest are inert.
 *
 * Two source shapes had to be right.  The two flag tests are written as
 * truth values, not as `== 0': c168 turns a one-bit AND of an addressable
 * char into btst when -- and only when -- the AND sits under a comparison,
 * and OMEGA.PRG has no btst on memory anywhere, against 81 sites that load
 * a char, widen it and mask one bit in front of a beq/bne.  And the two
 * tests inside the loop are one && , not a nested if: both of them fall
 * through to the increment, which is what an && gives.
 */
#include "portab.h"

#define MN_PLACED	0x04			/* the menu is parked under a dialog item */

EXTERN WORD isupper();			/* 0x2f44c */
EXTERN WORD tolower();			/* 0x2f46e */
EXTERN VOID bonk();				/* 0x1584a -- the refusal tone */

/*
 * One menu entry, eight bytes: a format string and the value it formats,
 * then the shortcut letter and the entry's own flags.
 */
typedef struct {
	LONG	mi_fmt;				/* printf format, or NULL for a blank line */
	WORD	mi_val;				/* its one argument */
	BYTE	mi_key;				/* shortcut letter; upper case means control */
	BYTE	mi_flag;			/* 0x02: the entry is passed over */
} MITEM;

/*
 * The menu itself.  Only the fields this module touches are named, the rest
 * is padding of the right width.
 */
typedef struct {
	LONG	mn_pad0;
	MITEM	*mn_item;			/* the entry array, one-based to the caller */
	WORD	mn_y;				/* where the menu is placed */
	WORD	mn_x;
	BYTE	mn_cnt;				/* entries in the array */
	BYTE	mn_flag;			/* 0x04: placed;  0x10: the taller line */
	WORD	mn_pad14;
	WORD	mn_pad16;
	WORD	mn_wid;
} MENU;

WORD mnukey(mn, key)
MENU *mn;
WORD key;
{
	WORD	i;
	WORD	c;

	if (!(mn->mn_flag & MN_PLACED) && (key == 27 || key == '`'))
		return (0);
	for (i = 0; i < mn->mn_cnt; i++) {
		c = mn->mn_item[i].mi_key;
		if (isupper(c))
			c &= 31;
		if (c && tolower(key) == c)
			return (i + 1);
	}
	if (!(mn->mn_flag & MN_PLACED))
		bonk();
	return (-1);
}
