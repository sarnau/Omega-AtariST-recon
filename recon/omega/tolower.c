/*
 * TOLOWER.C - the case converters, at 0x2f46e.
 *
 * All four call isupper or islower with jsr and none calls another of the
 * four, so they sit together above the two classifiers.
 *
 * tolower and toupper each end in a nop: the else arm's return branches to the
 * instruction after it, and as68 -k keeps that branch long enough for pass 2
 * to turn it into a nop rather than deleting it.
 *
 * Exact.  Four things had to line up, and only one of them was the source:
 * tolower and toupper are conditional expressions, not if/else -- an if/else
 * with a return in both arms emits the return's branch and the join branch,
 * where the original has one.  The rest were the compiler: c168 -v for the
 * flags rule in condbr, -i to keep `c - ' '` a sub rather than an add of -32,
 * and nextbra only firing on a line that starts with the branch, which is what
 * leaves the join label's branch for as68 -k to turn into the trailing nop.
 */
#include "portab.h"

EXTERN WORD isupper();			/* 0x2f44c */
EXTERN WORD islower();			/* 0x2f42a */

WORD tolower(c)
WORD c;
{
	return (isupper(c) ? c + ' ' : c);
}

WORD toupper(c)
WORD c;
{
	return (islower(c) ? c - ' ' : c);
}

VOID strlower(s)
BYTE *s;
{
	s--;
	while (*++s)
		if (isupper(*s))
			*s += ' ';
}

VOID strupper(s)
BYTE *s;
{
	s--;
	while (*++s)
		if (islower(*s))
			*s -= ' ';
}
