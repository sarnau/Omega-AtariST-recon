/*
 * TKSLMAX.C - how far the tank list's scroll bar reaches, at 0x24b84.
 *
 * The tank panel shows five names at a time out of tanknam[1..14] -- the draw
 * loop just below counts i to 5 -- so the top of the window can sit
 * anywhere from 0 to numtnk() - 5, which is numtnk() - 5 + 1 distinct
 * positions.  The two constants stay apart: writing numtnk() - 4 folds
 * them into one subq and loses the second instruction.
 *
 * A bar whose value never moves still needs a max of 1, because sldset()
 * clamps against sl_max - 1 and a zero would put the thumb at -1, so the
 * short list answers 1 rather than a count that has gone negative.
 *
 * Both callers hand the answer straight to the bar as its sl_max: the
 * screen's own setup builds the whole item list in one variadic call with
 * tag 36 in front of it, and the delete path re-sends it through
 * DLItem(13, 36, ...) after a name has gone.  numtnk() is called twice
 * rather than held in a local, which is why there is no frame here.
 *
 * Flags: the baseline plus -M, so the ?: tests its condition with a tst of
 * its own instead of reading the flags the subtraction left behind.  The
 * scroll callback at 0x2524e does the same thing after an add, so the flag
 * belongs to the whole file, not to this function.
 */
#include "portab.h"
#include "numtnk.h"
#include "simset.h"
#include "tkslmax.h"

WORD tkslmax()
{
	return (numtnk() - SS_NROWS > 0 ? numtnk() - SS_NROWS + 1 : 1);
}
