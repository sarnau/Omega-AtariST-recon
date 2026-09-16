/*
 * ISALPHA.C - isalpha and isdigit, at 0x2f3e0.
 *
 * isalpha reaches isupper and islower with jsr, not bsr, so they are not in
 * this object: doprint.c shows the assembler does shorten a same-object call,
 * which makes every jsr here a real module boundary.  isdigit is the one
 * doprint.c declares EXTERN and calls twice.
 *
 * Exact.  The booleans need c168 -v, which computes a relational used as a
 * value with Scc instead of branching around a load of 0 and a load of 1, and
 * which also stops the compiler re-testing a call's result -- the addq.l that
 * cleans the arguments off the stack names an address register, so the callee's
 * flags survive it.
 */
#include "portab.h"

EXTERN WORD isupper();			/* 0x2f44c */
EXTERN WORD islower();			/* 0x2f42a */

WORD isalpha(c)
WORD c;
{
	return (isupper(c) || islower(c));
}

WORD isdigit(c)
WORD c;
{
	return (c >= '0' && c <= '9');
}
