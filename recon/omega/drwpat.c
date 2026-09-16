/*
 * DRWPAT.C - fill a block of the screen from a sixteen-row pattern, at
 * 0x2a316.
 *
 * The fourth of the row-stepping primitives above gfxasm.s, and the one
 * blkclr's comment names: 0x2a1da saves a rectangle into a buffer, 0x2a248
 * erases one, 0x2a2ae fills one with a single word and this one fills one
 * from a pattern.  Like bltread and drwfill it walks a single plane, stepping
 * nplanes words per column and linewds words per row, and it draws wherever
 * drwaddr() points rather than at an (x,y).
 *
 * pat is sixteen words, one per raster line; start says which of them the
 * first row takes, and the index wraps back to zero at the end of the
 * sixteen so a block taller than the pattern repeats it.  All three callers
 * -- in the routine at 0x17778 -- pass start as 0.
 *
 * nbytes arrives in bytes and is halved into a word count, in place: it is
 * not a register parameter, and neither is rows, which the loop decrements
 * where it sits.  pat is, and stays in a5 for the life of the call, which is
 * what makes the pattern fetch the image's only long index off anything but
 * a0/d0 -- move.w 0(a5,d5.l),d5 at 0x2a346, the subscript widened and scaled
 * in the destination register before the load overwrites it.
 */
#include "portab.h"

EXTERN WORD *drwaddr();			/* 0x2a1b8 */

EXTERN UWORD nplanes;			/* 0x3922c -- words between plane-mates */
EXTERN UWORD linewds;			/* 0x390ce -- words per scan line */

VOID drwpat(rows, nbytes, pat, start)
WORD rows;
WORD nbytes;
register UWORD *pat;
WORD start;
{
	register WORD *p;
	register WORD *q;
	register WORD n;
	register WORD i;
	register WORD value;

	p = drwaddr();
	i = start & 15;
	nbytes = nbytes >> 1;
	while (--rows >= 0)
	{
		q = p;
		value = pat[i];
		n = nbytes;
		while (--n >= 0)
		{
			*p = value;
			p += nplanes;
		}
		if (++i > 15)
			i = 0;
		p = q + linewds;
	}
}
