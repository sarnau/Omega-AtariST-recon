/*
 * FLDXY.C - battlefield square to tactical viewport corner, at 0x20518.
 */
#include "portab.h"

EXTERN WORD vwtop();			/* 0x204b0 */
EXTERN WORD vwleft();			/* 0x20490 */

VOID fldxy(y, x, py, px)
WORD y;
WORD x;
WORD *py;
WORD *px;
{
	*px = 8008 + (x - vwleft()) * 8;
	*py = 8013 + (y - vwtop() + 1) * 8;
}
