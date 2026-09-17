#include "portab.h"
#include "colours.h"
#include "fillrec.h"
#include "fldmark.h"
#include "fldxy.h"

VOID fldmark(row, col)
WORD	row;
WORD	col;
{
	WORD y;
	WORD x;

	fldxy(row, col, &y, &x);
	fillrec(y - 8, x, y, x + 8, CLR_INVERT);
}
