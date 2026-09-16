/*
 * HILITE.C - invert one list line, at 0x23a28.
 */
#include "portab.h"

EXTERN VOID fillrec();			/* 0x29626 */

VOID hilite(y, x, w)
WORD y, x, w;
{
	fillrec(y, x - 2, y + 4, x + w + 2, 129);
}
