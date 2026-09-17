/*
 * DRWSHOT.C - draw one frame of a shot in flight, at 0x209c2.
 *
 * One function, 144 bytes, one link a6 frame and no tail gap.
 *
 * One call site, 0x20db8, and it is inside the 858-byte routine at 0x20b44
 * -- the one that owns "Bad Shot from %d,%d to %d,%d" (0x338e0).  That
 * routine takes (tank, row, col, kind), reads the firing tank's row and
 * column out of INVGet(tank, 23) and INVGet(tank, 22), turns the two
 * squares into viewport pixel corners with fldxy() (0x20518, eight units to
 * a square), works out a step count from max(abs(dy), abs(dx)) / 2, and then
 * walks the line.  Each pass computes the interpolated point (py, px),
 * calls 0x20984 to decide whether that point may be drawn at all, sets the
 * draw mode with setshow() (0x29eca), calls us, flips the screen, waits out
 * the remainder of two ticks with delay() (0x2095a), and calls 0x20ac2 to
 * rub the frame out again at (py + 4, px - 4).  So we are strictly the
 * painter: the caller owns the trajectory, the timing and the erase.
 *
 * No animation loop of our own, so delay() does not appear here.
 *
 * The glyph number.  Tdraw's group is 4, the same bank drwtank() (0x2178e)
 * takes 0..15 from and drwstep() (0x21110) takes 16..23 from; the shots
 * live from 24 up.  shotpic[] (0x33856) is three words, { 0, 1, 3 }, one
 * per weapon kind, and the odd steps of kinds 1 and 2 take the next glyph
 * so those two flicker between a pair while kind 0 does not.  The step's
 * parity is written as the division it compiles to, step / 2 == (step - 1)
 * / 2, not as a mask.  On top of that comes 5 * (x & 3): four copies of the
 * five shapes, each pre-shifted by one unit, chosen by the low two bits of
 * the x the caller interpolated, while the x actually handed to Tdraw is
 * rounded down to a multiple of four.  That is how a shot moves in units
 * finer than the blitter's alignment.  The arithmetic checks out against
 * the caller, which draws the burst at the target with glyph 44 = 24 + 5*4,
 * one past the last of the twenty.
 *
 * Tdraw() (0x17208) reads four arguments; this call pushes five, with a
 * trailing 2 that the callee never looks at.  The lea sp@(10),sp is
 * unambiguous, so the extra argument is in the original source, not in my
 * reading of it -- harmless in K&R C and presumably a leftover.
 *
 * shotpic is defined in sndfx.c: it sits in the battlefield file's table
 * run at 0x337ea..0x338cc, ahead of sndfx's literal (see sndfx.c).
 *
 * Names coined here: drwshot for the function and shotpic for the table.
 * Neither appears in any committed module.  Flags: the baseline, unchanged.
 */
#include "portab.h"
#include "drwshot.h"
#include "sndfx.h"
#include "tdraw.h"
#include "tile.h"
#include "tnkrec.h"

VOID drwshot(y, x, kind, step)
WORD	y;
WORD	x;
WORD	kind;
WORD	step;
{
	WORD	pic;

	if (kind >= SH_SHELL && kind < SH_BEAM) {
		pic = shotpic[kind];
		if (kind != 0 && step / 2 == (step - 1) / 2)
			pic++;
		pic += 5 * (x & 3);
		Tdraw(y + 4, (x & ~3) - 4, TG_TANKS, TNK_SHOT + pic, 2);
	}
}
