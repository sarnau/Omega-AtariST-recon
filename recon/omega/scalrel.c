/*
 * SCALREL.C - a logical corner plus a logical extent, in pixels, at 0x2c0ba.
 *
 * The corner goes through scalexy().  An extent above 3000 counts from 4000
 * in half cells, one above 1000 from 2000 in whole cells, and anything else
 * is pixels already.  A cell is 8 pixels in medium/high resolution and 4 in
 * low -- scalexy()'s coding, applied to a size.
 */
#include "portab.h"

EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */

EXTERN BYTE iscolor;			/* 0x392a6 */

VOID scalrel(y, x, dy, dx, ry, rx)
WORD y;
WORD x;
WORD dy;
WORD dx;
WORD *ry;
WORD *rx;
{
	WORD scale;

	scale = iscolor ? 4 : 8;
	scalexy(y, x, &y, &x);
	if (dy > 3000)
		*ry = y + (dy - 4000) * (scale >> 1);
	else if (dy > 1000)
		*ry = y + (dy - 2000) * scale;
	else
		*ry = y + dy;
	if (dx > 3000)
		*rx = x + (dx - 4000) * (scale >> 1);
	else if (dx > 1000)
		*rx = x + (dx - 2000) * scale;
	else
		*rx = x + dx;
}
