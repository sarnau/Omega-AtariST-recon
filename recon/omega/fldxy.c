/*
 * FLDXY.C - battlefield square to tactical viewport corner, at 0x20518.
 */
#include "portab.h"
#include "fldxy.h"
#include "vwleft.h"
#include "vwtop.h"

VOID fldxy(y, x, py, px)
WORD y;
WORD x;
WORD *py;
WORD *px;
{
	*px = 8008 + (x - vwleft()) * 8;
	*py = 8013 + (y - vwtop() + 1) * 8;
}
