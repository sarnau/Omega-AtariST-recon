/*
 * MNURUN.C - run one pull-down menu on its own, at 0x23118.
 *
 * One function, 248 bytes, between the rts at 0x23116 and the frame at
 * 0x23210.  One link a6 frame, no tail gap.
 *
 * Nothing reaches it.  There is no jsr and no bsr to 0x23118 anywhere in the
 * text, and the longword 0x00023118 appears in neither text nor data, so it
 * is not a stored hook either -- it is dead code the linker kept because it
 * shares a module with the menu routines that are used.  It is still the
 * clearest statement of what the group does, because it is the whole
 * sequence in one place: size the menu, draw it, then poll keyboard and
 * mouse until something picks an item.
 *
 * The parameter is the menu descriptor the rest of the group works on -- the
 * same block the bar loop at 0x22418 pulls out of the table at 0x36f46, with
 * the item vector at offset 4, the item count in the byte at 12, flags at 13
 * and the pixel width mnuwid stores at 18.  It is only passed along here,
 * never dereferenced, so this file declares no layout for it.
 *
 * The three helpers it decides on:
 *   mnukey  (0x23064) matches a keystroke against the items' accelerators.
 *           0 for Esc or '`', item+1 for a match, -1 for no.  So >= 0 is
 *           "the keystroke settled it" and is handed straight back.
 *   mnutrak (0x22d6a) tracks a button that is already down; -1 means still
 *           tracking, which is why the caller spins on it.
 *   mnuhit  (0x22bda) maps a position to the item under it and is used only
 *           for the cursor shape, 1 over an item and 2 off the menu.
 *
 * The empty while is what puts the nop at 0x231b6: with no body c168 has
 * nothing to branch over and as68 -k leaves the dead bra behind as a nop.
 * abtwait at 0x1575a has the same pair -- nop, then a bare mouse poll loop --
 * one layer up.
 *
 * Flags: the menu group's baseline plus
 *   -M  the ordered test after `item = ...' is on the register, tst.w d0,
 *       not tst.w -6(a6) in place.  All three sites.
 *   -Q  the ?: handed to Tmouse goes to d0 and is pushed once, rather than
 *       each arm pushing its own constant.
 *   -W  setshow((BYTE) -1) keeps the ext.w, as in msgwait, bigwait, prnask
 *       and simset.
 *   -@ccbconst  new, and only because -W is here too: see the report.  The
 *       move.b #-1 that carries `while ((BYTE) -1)' sets the flags itself,
 *       so -W's promotion of a byte constant must not reach a condition.
 */
#include "portab.h"

EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN WORD kbd_stat();			/* 0x2bc8c -- Bconstat(2), after a VBL poll */
EXTERN WORD keyget();			/* 0x2bcb0 -- wait for a stroke and translate it */
EXTERN WORD mnukey();			/* 0x23064 -- match a stroke to an item */
EXTERN VOID mnuwid();			/* 0x22f64 -- lay the items out, width to +18 */
EXTERN VOID mnudraw();			/* 0x22954 -- paint the menu */
EXTERN WORD mouschk();			/* 0x2b962 -- take a pending click, else moupos */
EXTERN WORD mnutrak();			/* 0x22d6a -- track the press, -1 while busy */
EXTERN WORD mnuhit();			/* 0x22bda -- the item under a position */
EXTERN VOID Tmouse();			/* 0x17970 -- set the cursor shape */

WORD mnurun(mp)
BYTE *mp;
{
	WORD	y;
	WORD	x;
	WORD	item;

	setshow((BYTE) -1);
	if (kbd_stat()) {
		if ((item = mnukey(mp, keyget())) >= 0)
			return (item);
	}
	mnuwid(mp);
	mnudraw(mp);
	while ((BYTE) -1) {
		if (kbd_stat()) {
			if ((item = mnukey(mp, keyget())) >= 0)
				return (item);
		}
		if (mouschk(7, &y, &x)) {
			while ((item = mnutrak(mp)) < 0)
				;
			return (item);
		}
		Tmouse(0, mnuhit(mp, y, x, &item) ? 1 : 2);
	}
}
