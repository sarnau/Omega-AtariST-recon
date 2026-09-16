#include "portab.h"

EXTERN VOID scalexy();			/* 0x2be24 */

EXTERN BYTE iscolor;			/* 0x392a6 */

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

	scale = iscolor ? 4 : 8;
	sy = scale;
	if (y > 7000)
		sy = sy >> 1;
	sx = scale;
	if (x > 7000)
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
