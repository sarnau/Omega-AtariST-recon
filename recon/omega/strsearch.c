/*
 * STRSEARCH.C - character search and the two span routines, at 0x2fd8a.
 *
 * A module of its own: the printf layer above reaches strchr with jsr, not bsr.
 *
 * memchr() here returns an index into the set rather than a pointer, and
 * returns the set length when the character is absent, which is what the two
 * span routines test against.  Neither is reachable in the shipped game.
 */
#include "portab.h"
#include "string.h"
#include "strsearch.h"

BYTE *strchr(s, c)
BYTE *s;
BYTE c;
{
	while (*s && *s != c)
		s++;
	return (s);
}

LONG strcspan(p, n, set, setlen)
BYTE *p;
WORD n;
BYTE *set;
WORD setlen;
{
	BYTE *start;

	start = p;
	while (n-- > 0 && memchr(set, setlen, *p) == setlen)
		p++;
	return (p - start);
}

LONG strspan(p, n, set, setlen)
BYTE *p;
WORD n;
BYTE *set;
WORD setlen;
{
	BYTE *start;

	start = p;
	while (n-- > 0 && memchr(set, setlen, *p) < setlen)
		p++;
	return (p - start);
}
