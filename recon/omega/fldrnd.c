/*
 * FLDRND.C - put a tank, or a team's start marker, on a random free
 * battlefield square, at 0x21540.
 *
 * The function fldocc.c calls "the random placer".  It draws candidate
 * squares from rand(62) + 1 in both axes -- which is how row 0 / row 63
 * and column 0 / column 63 were established as the wall border of the
 * 64x64 grid at 0x39f0e -- and asks 0x21904 whether the square will do:
 * unoccupied, not either team's start square, and its terrain code not
 * one of the twenty in the table at 0x3388c.  Five hundred darts, and if
 * every one misses it falls back to a straight scan of the interior,
 * row 1..62 by column 1..62, taking the first square that passes.  If
 * even that fails it returns 0 and the caller reports the failure.
 *
 * The argument is the tank index, and a negative one means a team rather
 * than a tank: -1 is team 0 and -2 is team 1, so the index into strty /
 * strtx is -1 - n.  0x17bce..0x17bf8 is the pair of call sites that
 * makes this plain -- it tests strty[0], places team -1 if it is zero,
 * then tests strty[1] and places team -2 -- and it is also why the
 * result is used as a success flag there.  For a real tank the square
 * goes into the tank's own registers, 23 the row and 22 the column, the
 * same two 0x20762 scans when it answers "which tank is on this square",
 * and the square is then marked occupied with the ori.b #128 that
 * fldocc() is the out-of-line copy of.  The other call site, 0x1c24a,
 * sits four bytes past fldocc's only caller in the per-tank setup loop
 * at 0x1c120: a start row of 64 or more means "no fixed square" and that
 * tank comes here instead of to its saved position.
 *
 * Note the placement test is asked with -1 for the tank, not n, in both
 * loops -- the square has to be free of every tank including this one,
 * because this one's old square has already been vacated.
 *
 * The cell access is fldocc.c's idiom, the column added to the row
 * pointer rather than the plain fldmap[row][col], which is what the
 * -@right body wants; it is one idiom used throughout these two modules
 * and most likely a macro in a shared header.
 */
#include "portab.h"

EXTERN WORD rand();			/* 0x15972 */
EXTERN BYTE fldok();			/* 0x21904 -- may this square take a tank? */
EXTERN VOID INVSet();			/* 0x2ce54 -- the setter twin of INVGet */

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- 64 rows of 64 cells */
EXTERN BYTE strty[];			/* 0x39033 */
EXTERN BYTE strtx[];			/* 0x39035 */

BYTE fldrnd(n)
WORD n;
{
	WORD i;
	BYTE ok;
	WORD row;
	WORD col;

	for (i = ok = 0; i < 500 && !ok; i++) {
		row = rand(62) + 1;
		col = rand(62) + 1;
		ok = fldok(row, col, -1);
	}
	if (!ok) {
		for (row = 1; row < 63; row++) {
			for (col = 1; col < 63; col++) {
				if (ok = fldok(row, col, -1)) {
					break;
				}
			}
			if (ok) {
				break;
			}
		}
	}
	if (ok) {
		if (n < 0) {
			strty[-1 - n] = row;
			strtx[-1 - n] = col;
		} else {
			INVSet(n, 23, row);
			INVSet(n, 22, col);
			*(col + fldmap[row]) |= 0x80;
		}
	}
	return ok;
}
