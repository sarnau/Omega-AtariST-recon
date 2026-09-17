/*
 * MINMAX.C - the integer helpers, at 0x3080a.
 *
 * The first of the modules past cmd2.c, and the start of the slot-bearing run
 * that ends at 0x30a34.  Every caller reaches these with jsr, and the two
 * unsigned routines have no caller at all, which is what marks the file as a
 * library module linked whole rather than game code.
 *
 * Each body is a conditional expression, not an if/else: an if/else leaves the
 * return's branch and the join branch both in place, and with samebra off under
 * -x that duplicate would survive.  The original has one branch per body.
 */
#include "portab.h"
#include "minmax.h"

WORD abs(val)
WORD val;
{
	return (val < 0 ? -val : val);
}

WORD max(a, b)
WORD a;
WORD b;
{
	return (a > b ? a : b);
}

WORD min(a, b)
WORD a;
WORD b;
{
	return (a < b ? a : b);
}

UWORD max_u(a, b)
UWORD a;
UWORD b;
{
	return (a > b ? a : b);
}

UWORD min_u(a, b)
UWORD a;
UWORD b;
{
	return (a < b ? a : b);
}
