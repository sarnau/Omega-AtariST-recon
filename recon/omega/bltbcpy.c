/*
 * BLTBCPY.C - the byte-stepping screen blit at 0x2a39e.
 *
 * gfxasm.s's blt_copy at 0x2aa9e does the same job a word at a time over
 * drwaddr(), so it needs an even width and an even start.  This is the C
 * fallback for when neither holds: it draws over drwbyte(), the address
 * setdraw() actually stored, and moves a byte at a time.
 *
 * The ST interleaves its bitplanes in words, so one plane's bytes run even,
 * odd, then a whole plane group on: from an even byte the next one is p + 1,
 * and from an odd byte it is p + nplanes*2 - 1.  That is the whole of the
 * inner loop.  A row ends by stepping the source on by skip and the
 * destination to q + linewds*2, the byte width of a scan line.
 *
 * Both products are written as a sum rather than a shift because that is what
 * the code generator emits -- two loads of the global, added -- and linewds
 * and nplanes are UWORD, so each term widens to long with and.l #$ffff.
 *
 * The sole caller is the sprite plotter at 0x1683a, which picks this routine
 * for blit modes 1 and 3 and for mode 0 when wide is odd, and blt_copy
 * otherwise; the masked twin at 0x2a424 stands in the same relation to
 * blt_mask.  The byte at 0x2a424 is not reconstructed here.
 *
 * (WORD) p is the cast the original has: without it the test on the low bit
 * is and.l #1 on the full pointer, and the shipped code is and.w #1.
 */

#include "portab.h"

EXTERN BYTE *drwbyte();			/* 0x2a1cc */

EXTERN UWORD nplanes;			/* 0x3922c -- words between plane-mates */
EXTERN UWORD linewds;			/* 0x390ce -- words per scan line */

VOID bltbcpy(image, high, wide, skip)
register BYTE *image;
WORD high;
WORD wide;
WORD skip;
{
	register BYTE *p;
	register BYTE *q;
	register WORD i;

	p = drwbyte();
	while (--high >= 0)
	{
		q = p;
		i = wide;
		while (--i >= 0)
		{
			*p = *image++;
			if ((WORD) p & 1)
				p += nplanes + nplanes - 1;
			else
				p++;
		}
		image += skip;
		p = q + linewds + linewds;
	}
}
