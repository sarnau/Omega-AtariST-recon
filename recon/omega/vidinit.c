/*
 * VIDINIT.C - the graphics entry point at 0x28f50, two functions.
 *
 * vidinit is the first thing the game's init at 0x156ba calls, with main's own
 * argc and argv handed straight through.  scrgem is the desktop/graphics flag:
 * scrinit at 0x28de0 clears it on the way into the game's screen mode and the
 * teardown at 0x28fe8 sets it again, so vidinit is a no-op once the screen is
 * already set up.
 *
 * The first time through, vidinit runs the copy-protection check and then
 * re-enters main from a stack that has been driven below the screen.  stkmain
 * is how: it recurses on itself, burning 82 bytes of stack a level -- ten of
 * arguments, eight of return address and frame, and a 64-byte local nothing
 * ever reads -- until the address of its own first parameter has passed the
 * limit.  At that depth it calls main and, when main comes back, Pterm(0).
 * The outer main never regains control.  The limit is Physbase() - 32768, the
 * base of the alternate page scralt, so the whole game runs with the stack
 * clear of both screen buffers.
 *
 * stkdone is what stops the second main from setting the stack up all over
 * again: the inner call finds it set, skips the block and only calls scrinit.
 *
 * The frame is the plain local total here -- 64 bytes of pad and link #-64,
 * with none of the four-byte reserve startup.c's argv frame carries.
 *
 * The module drops -F.  A pointer compared against a pointer branches unsigned
 * in this half of the image, and -F is the flag that makes the newer cluster
 * above 0x2f3e0 compare a pointer as a signed long; with it on, stkmain's test
 * assembles to ble rather than bls.
 *
 * DATA.  stkdone is this module's own: its one byte (and the pad) lies at
 * 0x35324, after the screen layer's tables in scrinit.c and before ldfont.c's
 * "FON".  scrgem stays scrinit.c's.
 */
#include "portab.h"

EXTERN LONG trap14();			/* 0x00064 -- crunts1.s: XBIOS, trap #14 */
EXTERN VOID Pterm();			/* 0x2f72c */
EXTERN VOID chkorig();			/* 0x2c1c6 */
EXTERN VOID scrinit();			/* 0x28de0 */
EXTERN WORD main();			/* 0x2c536 */

EXTERN BYTE scrgem;			/* 0x34abe - TRUE while the desktop is up */

BYTE stkdone = 0;			/* 0x35324 - the stack has been moved once */

VOID stkmain(stklim, argc, argv)
BYTE *stklim;
WORD argc;
BYTE **argv;
{
	BYTE pad[64];

	if ((BYTE *) &stklim > stklim)
		stkmain(stklim, argc, argv);
	else
		main(argc, argv);
	Pterm(0);
}

VOID vidinit(argc, argv)
WORD argc;
BYTE **argv;
{
	if (scrgem) {
		if (!stkdone) {
			stkdone = -1;
			chkorig();
			stkmain(trap14(2) - 32768L, argc, argv);
		}
		scrinit();
	}
}
