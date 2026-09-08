/*
 * COMMAND2.C - console output.
 *
 * Assembled without -n, which is what turns the two calls to PTPut into
 * bsr.s - the only two shortened calls in the original.
 */
#include "osbind.h"

extern long _PSPVal;			/* basepage, set by crunts1.s */
extern long _endgbl;			/* end of BSS, set by crunts1.s */

PTPut(ch)
char ch;
{
	if (ch == '\n')
		Cconout('\r');
	Cconout(ch);
}

puts(sp)
char *sp;
{
	while (*sp) {
		PTPut(*sp);
		sp++;
	}
}

putchar(ch)
char ch;
{
	PTPut(ch);
}
