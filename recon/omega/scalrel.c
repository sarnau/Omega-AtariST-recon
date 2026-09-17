/*
 * SCALREL.C - a logical corner plus a logical extent, in pixels, at 0x2c0ba.
 *
 * The corner goes through scalexy().  An extent above 3000 counts from 4000
 * in half cells, one above 1000 from 2000 in whole cells, and anything else
 * is pixels already.  A cell is 8 pixels in medium/high resolution and 4 in
 * low -- scalexy()'s coding, applied to a size.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "keyget.h"
#include "scalrel.h"

VOID scalrel(y, x, dy, dx, ry, rx)
WORD y;
WORD x;
WORD dy;
WORD dx;
WORD *ry;
WORD *rx;
{
	WORD scale;

	scale = iscolor ? CELLPX_LOW : CELLPX;
	scalexy(y, x, &y, &x);
	if (dy > EX_HALF - CO_SPAN)
		*ry = y + (dy - EX_HALF) * (scale >> 1);
	else if (dy > EX_CELL - CO_SPAN)
		*ry = y + (dy - EX_CELL) * scale;
	else
		*ry = y + dy;
	if (dx > EX_HALF - CO_SPAN)
		*rx = x + (dx - EX_HALF) * (scale >> 1);
	else if (dx > EX_CELL - CO_SPAN)
		*rx = x + (dx - EX_CELL) * scale;
	else
		*rx = x + dx;
}
