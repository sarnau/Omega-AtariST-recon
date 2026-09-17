/*
 * PLNMASK.C - one bit plane's and-mask and xor-value, at 0x295c4.
 *
 * The glyph plotter above fillrec() draws a two-colour pattern: every set bit
 * of the pattern byte takes the low nibble of the colour byte and every clear
 * bit the high nibble.  It does that a plane at a time, and this works out
 * the pair of words that reduce one plane to (pattern & *mask) ^ *xorv.
 *
 * plane is the plane's bit -- 1, 2, 4 or 8 -- so colors & plane is that
 * plane's bit of the pattern colour and (colors >> 4) & plane the same bit of
 * the background colour.  When the two agree the plane is solid: the mask is
 * zero, so the pattern drops out, and the xor carries the bit, -1 or 0.  When
 * they differ the plane is the pattern itself: the mask is -1 and the xor
 * inverts it whenever the pattern colour's bit is clear.
 *
 * Flags: the baseline plus -j, for the char register variable promoted where
 * it sits, and -M, so the two char register variables compare against each
 * other through a register rather than in place.
 */
#include "portab.h"
#include "plnmask.h"

VOID plnmask(mask, xorv, colors, plane)
register WORD *mask;
register WORD *xorv;
register BYTE colors;
register BYTE plane;
{
	register BYTE fore;

	fore = (colors >> 4) & plane;
	colors = colors & plane;
	if (colors == fore)
	{
		*mask = 0;
		*xorv = colors ? -1 : 0;
	}
	else
	{
		*mask = -1;
		*xorv = colors ? 0 : -1;
	}
}
