/*
 * DELAY.C - spin for n ticks of the 75 Hz clock, at 0x2095a.
 *
 * 42 bytes between the rts at 0x20958 and the frame at 0x20984.  The name
 * is not coined here: drwstep.c, explode.c and tnkmov.c all declare
 * EXTERN VOID delay() for this address, and all three pass a long --
 * delay(8L), delay(6L), delay(12L).  The argument is read with
 * add.l %fp@(8),%d0 straight onto timrd()'s result, which settles both
 * that it is a LONG and that the sum is written call-first.
 *
 * timrd (0x2b094) is the tick count mapdraw.c, mapblnk.c and prnwait.c
 * already declare LONG; prnwait's "quitat = timrd() + 720" is the same
 * deadline idiom one unit larger.  The idle routine called while waiting
 * is 0x15dd0, EXTERN VOID idle_tick() in kbd.c and mapdraw.c -- it runs
 * the mouse VBL and the sound so a busy wait does not freeze them.
 *
 * Nine call sites, all in the battlefield engine above: 0x20cd8, 0x20ddc,
 * 0x20e78, 0x20fba, 0x210bc, 0x211aa, 0x213be, 0x214c8 and 0x214ea.
 *
 * The loop is a plain while with an unbraced call for a body: c068 emits
 * the bra-to-test at 0x2096c, the body at 0x2096e and the test at
 * 0x20974, and the signed cmp.l/blt is timrd() < until with the call on
 * the left.  No trailing nop, so there is no explicit return.
 *
 * No string literals, no data.  Flags: the group baseline unchanged.
 */
#include "portab.h"

EXTERN LONG timrd();			/* 0x2b094 -- the 75 Hz tick count */
EXTERN VOID idle_tick();		/* 0x15dd0 -- run the idle timer once */

VOID delay(n)
LONG	n;
{
	LONG	until;

	until = timrd() + n;
	while (timrd() < until)
		idle_tick();
}
