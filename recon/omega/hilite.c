/*
 * HILITE.C - invert one list line, at 0x23a28.
 */
#include "portab.h"
#include "colours.h"
#include "coords.h"
#include "fillrec.h"
#include "hilite.h"

VOID hilite(y, x, w)
WORD y, x, w;
{
	fillrec(y, x - 2, y + CHR, x + w + 2, CLR_INVERT);
}
