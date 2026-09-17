/*
 * COMMAND2.C - console output.
 *
 * Assembled without -n, which is what turns the two calls to PTPut into
 * bsr.s - the only two shortened calls in the original.
 */
#include "portab.h"
#include "osbind.h"

VOID PTPut(ch)
BYTE ch;
{
	if (ch == '\n')
		Cconout('\r');
	Cconout(ch);
}

VOID puts(sp)
BYTE *sp;
{
	while (*sp) {
		PTPut(*sp);
		sp++;
	}
}

VOID putchar(ch)
BYTE ch;
{
	PTPut(ch);
}
