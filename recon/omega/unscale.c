#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "keyget.h"
#include "unscale.h"

VOID unscale(y, x, y2, x2, ry, rx)
WORD y;
WORD x;
WORD y2;
WORD x2;
WORD *ry;
WORD *rx;
{
	WORD sy;
	WORD sx;
	WORD scale;

	scale = iscolor ? CELLPX_LOW : CELLPX;
	sy = scale;
	if (y > CO_HALF - CO_SPAN)
		sy = sy >> 1;
	sx = scale;
	if (x > CO_HALF - CO_SPAN)
		sx = sx >> 1;
	scalexy(y, x, &y, &x);
	y2 -= y;
	if (y2 < 0)
		y2 -= sy - 1;
	*ry = y2 / sy;
	x2 -= x;
	if (x2 < 0)
		x2 -= sx - 1;
	*rx = x2 / sx;
}
