/*
 * ISUPPER.C - islower and isupper, at 0x2f42a.
 *
 * Neither calls the other, so nothing here contradicts the two sitting in one
 * object, and they are adjacent in the text.  Everything that classifies case
 * in this part of the library calls into these two.
 *
 * Exact.  The booleans need c168 -v, which computes a relational used as a
 * value with Scc instead of branching around a load of 0 and a load of 1, and
 * which also stops the compiler re-testing a call's result -- the addq.l that
 * cleans the arguments off the stack names an address register, so the callee's
 * flags survive it.
 */
#include "portab.h"

WORD islower(c)
WORD c;
{
	return (c >= 'a' && c <= 'z');
}

WORD isupper(c)
WORD c;
{
	return (c >= 'A' && c <= 'Z');
}
