/*
 * BLKCLR.C - erase a block of the screen, at 0x2a248.
 *
 * One of the four row-stepping primitives above gfxasm.s that all draw at
 * whatever address drwaddr() returns rather than at an (x,y): 0x2a1da saves a
 * rectangle into a buffer, this one erases one, 0x2a2ae fills one with a word
 * and 0x2a316 fills one from a sixteen-entry pattern.  The other three walk a
 * single plane, stepping nplanes words per column; this one clears words back
 * to back, so it takes out every plane at once.
 *
 * wide arrives in mono bytes -- pixels/8 -- and is scaled to the words one
 * row of the current resolution needs: halved for the one plane of high
 * resolution, doubled for the four of low, left alone for the two of medium.
 * All three come to the same 8*wide pixels, and linewds - wide is then the
 * word count from the end of one row to the start of the next.
 */
#include "portab.h"

EXTERN WORD *drwaddr();			/* 0x2a1b8 */

EXTERN BYTE ismono;			/* 0x38f8a */
EXTERN BYTE iscolor;			/* 0x392a6 */
EXTERN UWORD linewds;			/* 0x390ce */

VOID blkclr(high, wide)
register WORD high;
register WORD wide;
{
	register WORD i;
	register WORD skip;
	register WORD *p;

	p = drwaddr();
	if (ismono)
		wide = wide >> 1;
	else if (iscolor)
		wide = wide << 1;
	skip = linewds - wide;
	while (--high >= 0)
	{
		i = wide;
		while (--i >= 0)
			*p++ = 0;
		p += skip;
	}
}
