/*
 * FLDOK.C - may a cybertank stand on this battlefield square, at 0x21904.
 *
 * One function, 312 bytes, one link a6 frame and no tail gap.  It answers a
 * single question about one square of the 64x64 grid at 0x39f0e that
 * mapcell.c and fldocc.c document: bit 7 of a cell says a tank is standing
 * there and bits 0..6 are the terrain code.  The answer is a BYTE, and the
 * five callers use it straight from the flags the final move.b sets.
 *
 * The third argument is the tank asking.  A tank number from 0 up means "may
 * tank t move here": the square's own occupant is allowed to be t itself, and
 * only the always-impassable terrain is refused.  A negative one means "is
 * this square fit to place a tank on", and then a second, larger set of
 * terrain codes is refused as well.  The two arms are what the call sites
 * say:
 *   0xbd6a  and 0x21bee both push curtank (moveb 0x390da / extw) -- the mover
 *           asking whether the square it is about to step onto is legal.
 *   0x1858, 0x21584 and 0x215c4 all push the literal -1 (movew #-1).  0x1858
 *           sits in a double loop over rows and columns 1..62 that counts the
 *           squares this returns true for; 0x21584 and 0x215c4 are the two
 *           arms of the random placer at 0x21540 -- 0x21584 tests a
 *           rand(62)+1 candidate, and when 500 of those have failed 0x215c4
 *           walks the whole interior looking for any square at all.  The pair
 *           pins the argument order: both push row, then column, then the
 *           tank, and the scan at 0x215b0/0x215d4 steps the column in the
 *           inner loop, which is the argument at 8(a6)+2.
 *
 * The start squares are refused outright: strty[i] / strtx[i] for i = 0 and
 * 1, the two teams' fixed squares that drwstrt.c marks on the map.
 *
 * The two terrain tables are the reason this module is recognisable at all.
 * They hold terrain codes, which are ASCII characters -- the same codes
 * terrcol at 0x337f6 turns into colours, indexed by the cell byte masked with
 * 0x7f.  Neither is NUL-terminated in the image, so both are arrays of an
 * exact size rather than string literals:
 *   noenter at 0x3388c, 20 bytes, "=>?@ABCDHIJKRSUVWX\\^"  -- terrain no tank
 *           may ever enter.  The same twenty bytes appear a second time at
 *           0x32c74, in another module, and the loop there (0x18058..0x1809a,
 *           inside the routine at 0x17fb0) is instruction-for-instruction the
 *           one here, so the idiom is the author's, used twice.
 *   nostart at 0x337ea, ",-./01234FG" plus a NUL, the 12-byte array that sits
 *           immediately before terrcol -- terrain that is passable but may
 *           not be a tank's starting square.  The loop runs to 11, which is
 *           sizeof - 1: the array is written with an initialiser that leaves
 *           room for the terminator, where noenter's exactly fills it.
 *
 * The loop bounds are sizeof, not literals, and that is visible in the
 * object: 0x2198c compares i against 2 in place and branches signed, while
 * 0x219d4 and 0x21a24 load i into d0, compare the immediate against the
 * register, and branch bcc.  An unsigned right operand is what separates
 * them.  See the report: c068 -S types sizeof unsigned and c168 -@usizeof
 * keeps such a constant off the in-place compare row.
 *
 * Flags: the baseline plus c068 -c -S and c168 -@idx2d -@idx2dld -@right
 * -@idxreg -@relcidx -@usizeof -1.  Three of those are new; all are off by
 * default and the corpus is unchanged without them.
 */
#include "portab.h"

EXTERN WORD tnkat();			/* 0x20762 -- which tank is on (row, col) */

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */
EXTERN BYTE strty[];			/* 0x39033 -- the two teams' start rows */
EXTERN BYTE strtx[];			/* 0x39035 -- and their start columns */
EXTERN BYTE noenter[20];		/* 0x3388c -- terrain no tank may enter */
EXTERN BYTE nostart[12];		/* 0x337ea -- terrain no tank may start on */

BYTE fldok(y, x, t)
WORD	y;
WORD	x;
WORD	t;
{
	BYTE	ok;
	WORD	i;

	ok = -1;
	if (fldmap[y][x] & 128)
		if (tnkat(y, x) - 1 != t)
			ok = 0;
	for (i = 0; i < 2 && ok; i++)
		if (y == strty[i] && x == strtx[i])
			ok = 0;
	for (i = 0; i < sizeof(noenter) && ok; i++)
		if (fldmap[y][x] == noenter[i])
			ok = 0;
	if (t < 0)
		for (i = 0; i < sizeof(nostart) - 1 && ok; i++)
			if (fldmap[y][x] == nostart[i])
				ok = 0;
	return (ok);
}
