#include "portab.h"

/*
 * optchk -- 0x202ac, 30 bytes.  Test a group of simulation option bits.
 *
 * The simulation's display options live in one word at 0x39278 (`optword'
 * here -- no committed module names it yet; 0x2026a clears it at battle
 * start and 0x202f4 is its setter).  A caller names one or more bits and
 * gets back whether *all* of them are set, which is why the body ands and
 * then compares the product back against the mask rather than simply
 * testing it: with a two-bit mask `word & mask' would answer yes for either
 * bit alone, and `== mask' does not.  Every one of the 22 call sites passes
 * a single bit, so the distinction never shows at run time -- it shows in
 * the instructions.
 *
 * -v returns the relational chain unaided: cmp / seq / andi #1, no branch.
 * The compare loads the mask into d1 instead of naming 8(a6) in place; see
 * the flag note below.
 */

EXTERN WORD optword;			/* 0x39278 -- the simulation option bits */

WORD
optchk(mask)
WORD mask;
{
	return ((optword & mask) == mask);
}
