/*
 * SELMARK.C - XOR-highlight one selection line, at 0x239c6.
 */
#include "portab.h"

EXTERN VOID scalexy();			/* 0x2be24 -- logical to physical pixels */
EXTERN WORD scrhigh();			/* 0x2a01c -- physical screen height */
EXTERN VOID fillrec();			/* 0x29626 -- fill a rectangle */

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
	fillrec(py, px + 1, y + 5, x + len, 129);
}
