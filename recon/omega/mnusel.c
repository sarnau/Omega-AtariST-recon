/*
 * MNUSEL.C - take the pending menu selection, at 0x2293a.
 *
 * 26 bytes, the whole span between the rts at 0x22938 and the frame of
 * mnudraw at 0x22954: link a6,#-2 / move.w mnupend,-2(a6) / clr.w mnupend
 * / move.w -2(a6),d0 / unlk / rts.  No parameters -- the frame is read
 * only at -2 -- and all ten call sites push nothing and pop nothing.
 *
 * mnupend (0x36fa6) is the packed selection (menu << 8) + item.  It is
 * written in exactly two places, both in the menu module's event hook at
 * 0x228c6 and 0x228e8, from the bar tracker 0x22418 and the key matcher
 * 0x223c0; 0x223c0 builds its result as ((i + 1) << 8) + item and returns
 * 0 for no match, which is why clearing it here means "nothing pending".
 * Those are the only four references to the address in the whole image.
 *
 * Every caller unpacks it the same way, which is what fixes the sign of
 * the shift -- asr.w #8, so a signed WORD:
 *
 *	sel = mnusel();
 *	switch (sel >> 8) {
 *	...	f(sel & 0xff);
 *	}
 *
 * Ten of them, at 0x78, 0x21b0, 0x517e, 0x8b50, 0x9ad4, 0xdaaa, 0x182bc,
 * 0x1f428, 0x25a68 and 0x26fea -- one menu dispatcher per screen.
 *
 * The local copy is not optional: reading the global twice would give
 * two absolute word loads, and clearing first would lose the value.  The
 * store-then-clear-then-load shape is exactly `sel = mnupend; mnupend =
 * 0; return sel;' -- constant zero to memory is clr, and the return of a
 * plain local is the last statement, so it falls into the epilogue with
 * no branch.
 *
 * mnupend is bss and sits immediately after the twelve-slot menu bar
 * table at 0x36f46 (0x36f46 + 12 * 8 = 0x36fa6), whose own count and
 * flag bytes are at 0x36f44/0x36f45.  Adjacent commons like that come
 * from one module, and that module is mnunew/mnuadd's (0x2229e), not
 * this one -- so the declaration here is EXTERN.
 */
#include "portab.h"

EXTERN WORD mnupend;			/* 0x36fa6 -- (menu << 8) + item, 0 if none */

WORD mnusel()
{
	WORD	sel;

	sel = mnupend;
	mnupend = 0;
	return (sel);
}
