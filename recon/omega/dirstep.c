/*
 * DIRSTEP.C - advance a heading one notch toward another, at 0x20e9e.
 *
 * One function, 120 bytes, one link a6 frame and no tail gap.  Headings are
 * 0..7 clockwise from north, so "toward" has to pick the shorter way round a
 * circle of eight: the raw difference dir - cur is at most 7 in magnitude, and
 * a magnitude over 4 means the long way round, so the notch is taken against
 * the sign of the difference instead of with it.  A difference of exactly 4 is
 * half a turn either way and goes with the sign, which is why the test is
 * abs(diff) <= 4 and not < 4.  abs() is the library helper at 0x3080a.
 *
 * Both ends are then clamped rather than reduced modulo 8, and the clamp is
 * really a wrap: stepping off 7 lands on 8 and is sent to 0, stepping off 0
 * lands on -1 and is sent to 7.  Nothing else can reach those values, since
 * the step is at most one, so the two clamps and a modulo agree everywhere the
 * routine is actually used.  The first of them tests the value the assignment
 * left in a register, so the add and the comparison are one expression.
 *
 * The caller updates its own copy from the return value: the routine takes the
 * current heading by value and hands back the next one.  All four call sites
 * are in the two turn routines directly below.  0x20f16 walks register 62 (the
 * facing) round to a new one and 0x20ff0 walks register 19 (the hull), each
 * calling here once to open the loop and once at the bottom of it, in both
 * cases as (current heading, wanted heading) -- 0x20f50 pushes the cached
 * register at 0x36f42 under the target, 0x21042 the one at 0x36f38, and the
 * two bottom-of-loop calls push the running value the previous call returned.
 */
#include "portab.h"
#include "dirstep.h"
#include "stdlib.h"

WORD dirstep(cur, dir)
WORD cur;
WORD dir;
{
	WORD diff;
	WORD sign;
	WORD step;

	if (diff = dir - cur) {
		sign = (diff < 0 ? -1 : 1);
		step = (abs(diff) <= 4 ? sign : -sign);
	} else
		step = 0;
	if ((cur = cur + step) > 7)
		cur = 0;
	if (cur < 0)
		cur = 7;
	return (cur);
}
