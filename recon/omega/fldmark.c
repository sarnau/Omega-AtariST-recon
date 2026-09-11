#include "portab.h"

EXTERN VOID fldxy();			/* 0x20518 */
EXTERN VOID fillrec();			/* 0x29626 */

VOID fldmark(row, col)
WORD	row;
WORD	col;
{
	WORD y;
	WORD x;

	fldxy(row, col, &y, &x);
	fillrec(y - 8, x, y, x + 8, 129);
}
