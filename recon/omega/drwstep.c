/*
 * DRWSTEP.C - flash the arrow for the square a cybertank is stepping into,
 * at 0x21110.
 *
 * One function, 186 bytes, one link a6 frame and no tail gap.  It sits on
 * the 9x9 tactical viewport, not on the 64x64 map: the pixel corner comes
 * from fldxy() (0x20518), whose bases are 8008 and 8013 with eight units to
 * a square, the same pair drwstrt() uses, while the map proper starts at
 * (8021, 8012) with one unit to a square.
 *
 * One call site, 0x18ff4, inside the scan engine at 0x18e22 -- this is the
 * arrow animation the sweep plays as it walks outward, not a move.  Six call
 * sites hand that engine a (kind, last-register) pair, and three of them are
 * the DETECT OBSTRUCTION opcodes.
 * It pushes 0x36f02 -- the tank the simulator is currently running -- and
 * nothing else, and the line before it is 0x20f16(0x36f02, dir), the
 * routine that walks a tank round to a new facing one notch at a time and
 * finishes with INVSet(tank, 62, dir).  So attribute 62 is the facing, the
 * argument here is a tank number, and this call is the step that follows
 * the turn.
 *
 * tnkcur() (0x2031a) is the cache in front of INVGet(): it stores
 * attribute 23 (the row) in 0x36f40, 22 (the column) in 0x36f36, 19 in
 * 0x36f38 and 62 (the facing) in 0x36f42.  0x21a3c then adds the facing's
 * step to (row, column) out of the delta tables at 0x338bc and 0x338ac,
 * range-checks the result against the limit pair at 0x338a0 / 0x338a6
 * selected by its last argument, and returns a BYTE: true with the new
 * square in *y and *x, false with the old square put back.  It is being
 * reconstructed in parallel this round, so fldstep is my name for it and
 * should give way to whatever that module settles on; the same goes for
 * fldvis (0x20730), fldrdw (0x207d2) and delay (0x2095a), none of which
 * any committed module names yet.
 *
 * The glyph is 15 + facing, or 23 when the facing is 0, so facings 1..7
 * take glyphs 16..22 and facing 0 takes 23 -- eight consecutive arrows in
 * the game font, reached the way the object literally writes it (move.w
 * #15 first, then add the global; writing facing + 15 compiles the other
 * way round and misses by three words).  Tdraw's third argument is 4 here
 * against drwstrt's 3.  The arrow stands for eight ticks of delay() -- a
 * tenth of a second -- and fldrdw(y, x, 2) then paints the square back.
 *
 * No string literals are referenced.
 *
 * Flags: the baseline plus -Q, for the ?: handed straight to Tdraw as an
 * argument: the original works it out in d0 and pushes once after the join,
 * where the kit pushes from inside each arm.  Same use as mourimg.
 */
#include "portab.h"

EXTERN VOID tnkcur();			/* 0x2031a -- cache one tank's 23/22/19/62 */
EXTERN BOOLEAN fldstep();		/* 0x21a3c -- the square one step along a facing */
EXTERN WORD fldvis();			/* 0x20730 -- is the square in the tactical viewport */
EXTERN VOID fldxy();			/* 0x20518 -- square -> viewport pixel corner */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID delay();			/* 0x2095a -- spin for n ticks of timrd() */
EXTERN VOID fldrdw();			/* 0x207d2 -- repaint one square as it stands */

EXTERN WORD tnkrow;			/* 0x36f40 -- attribute 23 of the cached tank */
EXTERN WORD tnkcol;			/* 0x36f36 -- attribute 22 */
EXTERN WORD tnkdir;			/* 0x36f42 -- attribute 62, the facing 0..7 */

VOID drwstep(tank)
WORD	tank;
{
	WORD	sy;
	WORD	sx;
	WORD	y;
	WORD	x;

	tnkcur(tank);
	if (fldstep(tnkrow, tnkcol, tnkdir, &y, &x, 1) && fldvis(y, x)) {
		fldxy(y, x, &sy, &sx);
		Tdraw(sy, sx, 4, tnkdir ? 15 + tnkdir : 23);
		delay(8L);
		fldrdw(y, x, 2);
	}
}
