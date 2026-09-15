/*
 * KBWAIT.C - the keyboard, mouse and joystick wait layer, at 0x15732..0x1584a.
 *
 * Five link a6 frames and no tail gap, 280 bytes.  No .data.
 *
 *   0x15732  kbchk    40  is a key, a click or the joystick waiting
 *   0x1575a  abtwait  56  throw away every pending key and click
 *   0x15792  kbwait   36  clear, wait for a stroke while idling, clear again
 *   0x157b6  kbtime   84  wait n*7 ticks or for a stroke -- DEAD
 *   0x1580a  ticwait  64  wait n*7 ticks, then clear -- DEAD
 *
 * kbchk, abtwait and kbwait are named by their committed callers, twenty and
 * more each.  kbtime and ticwait have no reference of any kind -- no
 * absolute long at either alignment, no pc-relative jsr, lea or pea, no bsr
 * of either width -- so both are dead; their names are COINED.  f15d68
 * 0x15d68 is a PLACEHOLDER for a function outside this file, and follows
 * whatever its own file calls it.
 *
 * BYTE-IDENTICAL: 280 bytes, 0 masked and 0 strong mismatches.  Every
 * function alone, and the module, matches exactly once in the text.
 *
 * FLAGS: the base plus -P (kbtime's ext.l of n lands in d3, not in d1 over
 * the saved tick count) and -n (the ext.l kept after muls #7 in ticwait).
 *
 * -H WAS EXTENDED FOR THIS FILE.  kbchk's three-way || has sne d0 / tst.b d0
 * at the || join; -H emitted that sne only for &&.  It now applies to || as
 * well.  233 committed modules carry -H, and every one of the 319 committed
 * objects was compared byte for byte before and after the change: none
 * differ.  The sne / tst.b pair occurs six times in the image.
 */
#include "portab.h"

EXTERN WORD kbstat();			/* 0x1c9cc -- a key is waiting */
EXTERN BOOLEAN mouchk();		/* 0x1c9be -- a click is waiting */
EXTERN WORD joychk();			/* 0x1c9e8 -- joystick, a stub */
EXTERN WORD kbget();			/* 0x1c9da -- take a key */
EXTERN WORD getmous();			/* 0x1c96c -- take a click */
EXTERN VOID idle_tick();		/* 0x15dd0 -- run the idle timer once */
EXTERN LONG timrd();			/* 0x2b094 -- the tick count */
EXTERN WORD f15d68();			/* 0x15d68 -- counts non-null longs in a 5 x 14-byte table at 0x38f20 */

WORD kbchk()
{
	return (kbstat() || mouchk() || joychk());
}

VOID abtwait()
{
	WORD y, x;

	while (kbstat())
		kbget();
	while (getmous(7, &y, &x))
		;
	joychk();
}

VOID kbwait()
{
	abtwait();
	while (!kbchk())
		idle_tick();
	abtwait();
}

VOID kbtime(n)
WORD n;
{
	LONG t;

	n *= 7;
	t = timrd();
	while (!kbchk() && (!n || t + n > timrd())) {
		if (f15d68())
			idle_tick();
	}
}

VOID ticwait(n)
WORD n;
{
	LONG t;

	t = timrd() + n * 7;
	while (timrd() < t) {
		if (f15d68())
			idle_tick();
	}
	abtwait();
}
