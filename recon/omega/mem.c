/*
 * MEM.C - the block and search primitives, at 0x30894.
 *
 * The second module of the slot-bearing tail.  memchr is the one strsearch.c
 * already calls with jsr and declares EXTERN, and its signature there --
 * memchr(set, setlen, *p), returning an index rather than a pointer -- matches
 * this definition, which is what ties the two together.
 *
 * Every function here takes its pointer in a register.  The movem saves one
 * register more than the epilogue restores and the extra is discarded with
 * tst.l (sp)+: that spare register is this module's argument slot.
 */
#include "portab.h"
#include "mem.h"

VOID memmove_src2dest(src, dest, n)
register BYTE *src;
register BYTE *dest;
register WORD n;
{
	if (src > dest) {
		while (n--)
			*dest++ = *src++;
	} else {
		src += n;
		dest += n;
		while (n--)
			*--dest = *--src;
	}
}

VOID memset(p, n, c)
register BYTE *p;
register BYTE c;
register WORD n;
{
	while (n-- > 0)
		*p++ = c;
}

WORD memchr(s, n, c)
register BYTE *s;
WORD n;
register BYTE c;
{
	register WORD i;

	i = 0;
	while (i < n && c != *s++)
		i++;
	return (i);
}

WORD findshort(p, n, val)
register UWORD *p;
WORD n;
register UWORD val;
{
	register WORD i;

	i = 0;
	while (i < n && val != *p++)
		i++;
	return (i);
}

/*
 * The condition codes are saved across the s-- because the comparison is made
 * before the postfix decrement is applied, the same shape doprint.c's fmtchr
 * has for its ++.
 */
WORD strrchr_offset(s, n, c)
register BYTE *s;
WORD n;
register BYTE c;
{
	register WORD i;

	i = n;
	while (i > 0 && c != *s--)
		i--;
	return (i - n);
}
