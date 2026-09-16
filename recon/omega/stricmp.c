/*
 * STRICMP.C - the two case-insensitive string tests, at 0x2f526.
 *
 * Both reach tolower with jsr, so neither is in tolower.c, and neither calls
 * the other, so nothing argues against the two sharing an object.
 *
 * The second returns -1 when s1 sorts after s2 and 0 otherwise -- it is a
 * predicate rather than a three-way compare, and never reports "less".
 *
 * Exact.  Getting here needed the char compare (a skeleton row, not a type
 * promotion), the evaluation order of a binop with two hard operands, and four
 * flags -- and one source detail: the -1 is written (BYTE) -1, which is what
 * c168's -b turns into a byte immediate.  Plain -1 gives a word move.
 */
#include "portab.h"

EXTERN WORD tolower();			/* 0x2f46e */

BOOLEAN stricmp(s1, s2)
BYTE *s1;
BYTE *s2;
{
	while (*s1) {
		if (*s1 != *s2 && tolower(*s1) != tolower(*s2))
			return (FALSE);
		s1++;
		s2++;
	}
	return (*s2 == 0);
}

BOOLEAN strigt(s1, s2)
BYTE *s1;
BYTE *s2;
{
	while (*s1) {
		if (tolower(*s1) > tolower(*s2))
			return ((BYTE) -1);
		if (tolower(*s1) < tolower(*s2))
			return (FALSE);
		s2++;
		s1++;
	}
	return (FALSE);
}
