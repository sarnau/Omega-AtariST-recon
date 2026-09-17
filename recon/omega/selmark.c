/*
 * SELMARK.C - XOR-highlight one selection line, at 0x239c6.
 */
#include "portab.h"
#include "colours.h"
#include "fillrec.h"
#include "keyget.h"
#include "scrsize.h"
#include "selmark.h"

VOID selmark(y, x, len)
WORD	y;
WORD	x;
WORD	len;
{
	WORD	py;
	WORD	px;

	scalexy(y, x, &py, &px);
	py++;
	if (scrhigh() >= 300)
		py++;
	fillrec(py, px + 1, y + 5, x + len, CLR_INVERT);
}
