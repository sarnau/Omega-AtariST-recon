/*
 * MNUITEM.C - set one property of one menu item, by menu number, at 0x2271a.
 *
 * One function, 94 bytes, the whole span between the rts at 0x22718 and the
 * frame at 0x22778 (mnuitms).  One link a6 frame, no locals, no tail gap.
 *
 * This is the menu module's workhorse: 105 `jsr 0x2271a' in the text segment,
 * one of them mnuitms' own loop body at 0x22792.  omega/fixmenu.c and
 * omega/teamsel.c both name it mnuitem and write mnuitem(2, 5, 16).
 *
 * It is the by-number front end of mnuset (0x23210), which takes the menu
 * descriptor as a pointer.  Everything it does is the addressing: turn a
 * one-based menu number into the descriptor the bar is holding, then hand the
 * rest of the argument list straight through.
 *
 *   - The number is decremented first and then tested in place -- subq #1,8(a6)
 *     followed by tst.w 8(a6), not a branch on the subtract's own flags -- so
 *     `num--' is a statement of its own and `num < 0' is a separate test on a
 *     variable, which is what puts the tst in memory rather than in a register.
 *     mnuset's item check one level down has exactly this shape, and mnuqry
 *     (0x227ae) differs from it only in allowing -1: there the first test is
 *     cmpi.w #-1,8(a6), because -1 asks that function for the menu count.
 *   - Out of range, Error() prints and returns, and the forward to mnuset goes
 *     ahead regardless -- there is no branch around it.  Same as mnuset.
 *   - The literal is written out here even though mnuqry carries the identical
 *     text: Alcyon pools nothing, and the image duly holds "Invalid menu num
 *     (%d)" twice, at 0x3395e for this function and at 0x33974 for mnuqry, the
 *     two copies adjacent because this module's 22 bytes of data come first.
 *
 * mnucnt (0x36f44) is the live menu count as a BYTE -- moveb then extw at
 * every one of its readers.  mnunew (0x2229e) clears it together with the flag
 * byte at 0x36f45, and mnuadd (0x222b2) refuses past twelve with "Too many
 * menus" and bumps it with addq.b.  mnubtab (0x36f46) is the bar itself, eight
 * bytes a slot: mnuadd stores the descriptor pointer at 0, the running x at 4
 * and strlen(title) * 4 + 8 at 6, and mnurun's caller at 0x22418 walks the same
 * slots.  Only the descriptor is wanted here, so the index is asl.w #3 and the
 * load is a long at offset 0 of the indexed slot.
 *
 * The four forwarded arguments are four independent words, pushed as four
 * separate move.w -- not a long and two words.  That is what makes mnuset's
 * fourth parameter, a union read as a long at 16(a6) for tag 39 and as a word
 * at the same 16(a6) otherwise, work from either kind of call site: a caller
 * writing mnuitem(m, i, 39, s) for a string passes one long that lands in vhi
 * and vlo together, and a caller writing mnuitem(2, 5, 16) passes a word that
 * lands in vhi with vlo left as whatever the stack held.
 *
 * Flags: the module baseline, nothing added.
 */
#include "portab.h"

typedef struct {
	BYTE	cnt;			/* menus on the bar */
	BYTE	flag;			/* 0x10: the bar is five units high */
} MNUSTAT;
EXTERN MNUSTAT mnustat;		/* 0x36f44 -- mnunew.c */

/* One slot of the assembled menu bar, eight bytes; mnuadd fills all three. */
typedef struct {
	BYTE	*mb_menu;			/* the menu descriptor */
	WORD	mb_x;				/* where its title sits on the bar */
	WORD	mb_wid;				/* strlen(title) * 4 + 8 */
} MBAR;

EXTERN VOID Error();			/* 0x15be4 -- report and carry on */
EXTERN VOID mnuset();			/* 0x23210 -- the pointer-taking setter */

EXTERN MBAR mnubtab[];			/* 0x36f46 -- the bar, twelve slots */

VOID mnuitem(num, item, tag, vhi, vlo)
WORD num;
WORD item;
WORD tag;
WORD vhi;
WORD vlo;
{
	num--;
	if (num < 0 || num >= mnustat.cnt)
		Error("Invalid menu num (%d)", num);
	mnuset(mnubtab[num].mb_menu, item, tag, vhi, vlo);
}
