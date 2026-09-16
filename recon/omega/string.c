/*
 * STRING.C - number conversion, printer bindings and the string routines,
 * at 0x2fc16.  strcat reaches strcpy with bsr, which is what holds the module
 * together; everything else here is a leaf or calls the OS.
 *
 * Two of these are empty.  They are not padding: each has its own frame, so
 * they were written as empty functions and kept.
 */
#include "portab.h"

EXTERN LONG trap();			/* 0x00044 -- crunts1.s: GEMDOS, trap #1 */

VOID strcpy();

WORD atoi(s)
BYTE *s;
{
	BYTE neg;
	WORD n;

	n = 0;
	if (*s == '-') {
		neg = -1;
		s++;
	} else
		neg = 0;
	while (*s >= '0' && *s <= '9') {
		n = n * 10 - (*s - '0');
		s++;
	}
	if (neg)
		return (n);
	return (-n);
}

VOID prninit()
{
}

VOID prnout(c)
WORD c;
{
	trap(0x5, c);
}

WORD prnready()
{
	if (trap(0x11))
		return (1);
	else
		return (0);
}

VOID prndone()
{
}

VOID strcat(dst, src)
BYTE *dst;
BYTE *src;
{
	while (*dst)
		dst++;
	strcpy(dst, src);
}

WORD strcmp(a, b)
BYTE *a;
BYTE *b;
{
	while (*a || *b) {
		if (*a > *b)
			return (1);
		if (*a < *b)
			return (-1);
		a++;
		b++;
	}
	return (0);
}

VOID strcpy(dst, src)
BYTE *dst;
BYTE *src;
{
	do
		*dst++ = *src;
	while (*src++);
}

WORD strlen(s)
BYTE *s;
{
	WORD n;

	n = 0;
	while (*s++)
		n++;
	return (n);
}
