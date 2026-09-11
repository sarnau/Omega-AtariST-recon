/*
 * MNUITMS.C - send one menu message to a run of items, at 0x22778.
 *
 * One function, 54 bytes, a single link a6 frame with no locals and no tail
 * gap.  It is the plural half of the pair whose singular is mnuitem() at
 * 0x2271a: mnuitem sends one property change to one item, this walks first
 * through last and sends the same one to each.  omega/fixmenu.c and
 * omega/mnubar.c already name both -- mnuitms(2, 1, 3, 16) greys the first
 * three entries of menu 2, and mnubar.c's mnuitms(i + 1, 1, mnuqry(i + 1, 0,
 * 36), 24) enables every entry of menu i+1, however many mnuqry says it has.
 *
 * Six word parameters, though no caller passes more than four: every one of
 * the fourteen call sites (0x1fe, 0x216, 0x22e, 0x53a, 0x4caa, 0x8d5c, 0x8d74,
 * 0x8da0, 0xa1f6, 0xa222, 0xfcc4, 0x1de60, 0x2380e, 0x25d66) pushes menu,
 * first, last and tag and pops eight bytes.  The two trailing words are the
 * value the tag carries -- mnuset() at 0x23210 takes it as a union, a word for
 * most tags and a long for 39, and mnuitem forwards it as two independent
 * words so that a caller may pass either.  This function forwards those same
 * two words on, and since every live call site uses only the enable/disable
 * tags 16 and 24, which read no value at all, the two slots are never written
 * by a caller and never read by the callee.  They are still declared here:
 * K&R cannot name 16(a6) and 18(a6) otherwise, and the movew pair at 0x2277e
 * proves both are named.
 *
 * The loop is the ordinary pre-tested form -- bra to the test, body, increment
 * the parameter in place with addq, then movew first,d0 / cmpw last,d0 / ble.
 * `first' is the parameter itself, bumped where it sits at 10(a6); no local is
 * allocated, which is why link is #0.
 *
 * Byte-identical: 54 bytes, no unmasked mismatch, and the only masked words
 * are the jsr's own target.  Masking the relocated words, this shape occurs
 * exactly once in the whole text segment, so the match is the function itself
 * and not a coincidence of size.
 */
#include "portab.h"

EXTERN VOID mnuitem();			/* 0x2271a -- the singular form */

VOID mnuitms(mn, first, last, tag, v1, v2)
WORD mn;				/* menu number, 1-based */
WORD first;				/* first item, 1-based; 0 is the menu */
WORD last;				/* last item, inclusive */
WORD tag;				/* the message, as mnuset() numbers them */
WORD v1;				/* the value: high word, or the whole word */
WORD v2;				/* the value: low word of a long */
{
	while (first <= last) {
		mnuitem(mn, first, tag, v1, v2);
		first++;
	}
}
