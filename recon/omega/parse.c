/*
 * PARSE.C - token scanning, a case-insensitive prefix match and console
 * input, at 0x2fe42.
 *
 * The module runs on past this file's end -- 0x2ff4a reaches 0x2ff9a with bsr
 * -- so this is the first part of a larger unit, added a few functions at a
 * time and checked with omega_diff.py.
 */
#include "portab.h"

EXTERN LONG trap();			/* 0x00044 -- crunts1.s: GEMDOS, trap #1 */
EXTERN BYTE *strchr();			/* 0x2fd8a */
EXTERN WORD tolower();			/* 0x2f46e */
EXTERN WORD min();			/* 0x30840 */
EXTERN VOID doprnt();			/* the formatter, 0x30156 */
EXTERN VOID putchar();			/* its console output hook, 0x307f8 */
EXTERN VOID PTPut();			/* 0x307a2 */
EXTERN VOID strcpy();			/* 0x2fd3e */

/*
 * This file's own bss (c068 -G), in the image's order: 0x38eac..0x38eb2.
 */
WORD _ungotc;			/* 0x38eac -- the pushed-back character */
BYTE *_sbufp;			/* 0x38eae -- where sprintf is currently writing */

/*
 * This file's own data: 0x36396, after fileio.c's string pool.
 */
BYTE _ungot = 0;			/* 0x36396 -- a character has been pushed back */

WORD kbhit();
VOID tick();

BYTE *skipto(s, set)
BYTE *s;
BYTE *set;
{
	while (*s && *strchr(set, *s) == '\0')
		s++;
	return (s);
}

BYTE *skipover(s, set)
BYTE *s;
BYTE *set;
{
	while (*s && *strchr(set, *s) != '\0')
		s++;
	return (s);
}

WORD prefixmatch(a, b)
BYTE *a;
BYTE *b;
{
	while (*a) {
		if (*b == '\0' || tolower(*a) != tolower(*b))
			return (0);
		a++;
		b++;
	}
	return (-1);
}

VOID conopen()
{
}

VOID conclose()
{
}

WORD conin()
{
	if (_ungot) {
		_ungot = 0;
		trap(0x2, _ungotc);
		return (_ungotc);
	} else
		return ((WORD) trap(0x1));
}

/* Note the names: external identifiers are eight characters significant, so
   conwait and conwtim must differ inside that. */
WORD conwait()
{
	while (kbhit())
		;
	_ungot = 0;
	return (_ungotc);
}

WORD conwtim(n)
UWORD n;
{
	if (n) {
		while (n-- > 0) {
			if (!kbhit())
				return (-1);
			tick();
		}
		return (0);
	}
	while (kbhit())
		;
	return (-1);
}

/*
 * Returns 0 when a character is waiting and 1 when none is.  Crawio with 0xff
 * polls without blocking; a zero low word means the key had no ASCII value, so
 * the scancode is folded into 0x100 upward instead.
 */
WORD kbhit()
{
	LONG c;

	if (!_ungot) {
		c = trap(0x6, 0xff);
		if (c) {
			if ((c & 0xffffL) == 0)
				_ungotc = (WORD) ((c >> 16) + 256);
			else
				_ungotc = (WORD) c;
			_ungot = -1;
		}
	}
	if (_ungot)
		return (0);
	return (1);
}

VOID conout(c)
BYTE c;
{
	trap(0x6, c);
}

VOID conflush()
{
}

VOID conrs(s, maxlen)
BYTE *s;
WORD maxlen;
{
	BYTE pstr[130];

	pstr[0] = (BYTE) min(maxlen, 128);
	trap(0xa, pstr);
	PTPut(10);
	pstr[pstr[1] + 2] = '\0';
	strcpy(s, &pstr[2]);
}

VOID tick()
{
	WORD i;

	for (i = 0; i < 10000; i++)
		;
}

/*
 * printf and sprintf both hand doprnt a pointer to the first variadic
 * argument, written as &fmt + 1, together with the routine that consumes each
 * character.
 */
VOID printf(fmt)
BYTE *fmt;
{
	doprnt(fmt, &fmt + 1, putchar, 0L);
}

VOID sputc(c)
BYTE c;
{
	*_sbufp++ = c;
}

VOID sprintf(buf, fmt)
BYTE *buf;
BYTE *fmt;
{
	_sbufp = buf;
	doprnt(fmt, &fmt + 1, sputc, 0L);
	*_sbufp = '\0';
}
