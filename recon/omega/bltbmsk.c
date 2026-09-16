/*
 * BLTBMSK.C - the byte-stepping masked screen blit, at 0x2a424.
 *
 * gfxasm.s carries blt_mask(image, mask, high, wide, skip) at 0x2aa34, which
 * does *dest = (*dest & *mask++) | *image++ a word at a time.  It can only do
 * that because it halves wide to a word count, so an odd byte width has no
 * word form at all.  This is the C original it replaced: the same five
 * arguments in the same order, the same or-through-a-mask, stepping one byte
 * per column instead of one word.
 *
 * The bitmap draw at 0x1673a is what picks between them.  Its mode byte
 * switches four ways; case 2 tests wide & 1 and calls 0x2aa34 when the width
 * is even and this function when it is odd, and case 3 calls this one
 * unconditionally.  0x2a39e is the plain twin, the byte form of blt_copy.
 *
 * The destination walks the plane a byte at a time, and the ST's interleave
 * is why the step is not uniform: the two bytes of a plane word are the two
 * halves of a sixteen-pixel group, so an even address advances by one to its
 * own high byte and an odd one jumps nplanes*2 - 1 bytes to the next group's
 * low byte.  The row start is remembered in q and the next row is q plus
 * linewds twice -- linewds counts words and the pointer is bytes.
 *
 * The (WORD) cast on the parity test is not decoration.  The pointer is long,
 * and the original tests it with and.w #1; without the cast c168 masks the
 * whole long and the function grows by four bytes.
 *
 * Flags: the group baseline plus -M for the reload after each loop's in-place
 * subq, -j for the char register variable m promoted where it sits, -Z so the
 * row-start sum is built in the scratch register and moved to p rather than
 * split into p, and -P for the word-to-long promotions of nplanes and linewds
 * -- with -y already on, EXTL comes out as and.l #65535 and the operand lands
 * in d3, which is the shape the image has.  cp68 gets -R for the fourth
 * address register variable; the shipped three-entry aregtab would spill q to
 * the frame and the movem would come out d6-d7/a3-a5.
 */

#include "portab.h"

EXTERN BYTE *drwbyte();			/* 0x2a1cc */

EXTERN UWORD nplanes;			/* 0x3922c -- words between plane-mates */
EXTERN UWORD linewds;			/* 0x390ce -- words per scan line */

VOID bltbmsk(image, mask, high, wide, skip)
register BYTE *image;
register BYTE *mask;
WORD high;
WORD wide;
WORD skip;
{
	register BYTE *p;
	register BYTE *q;
	register BYTE m;
	register WORD i;

	p = drwbyte();
	while (--high >= 0)
	{
		q = p;
		i = wide;
		while (--i >= 0)
		{
			m = *mask++;
			*p = (*p & m) | *image++;
			if ((WORD) p & 1)
				p += nplanes + nplanes - 1;
			else
				p++;
		}
		mask += skip;
		image += skip;
		p = q + linewds + linewds;
	}
}
