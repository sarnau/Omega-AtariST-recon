/*
 * DRAWBOX.C - draw a rectangle outline, at 0x23e18.
 */
#include "portab.h"
#include "drawbox.h"
#include "fillrec.h"

VOID drawbox(top, left, bottom, right, color)
WORD top, left, bottom, right, color;
{
	fillrec(top, left, top + 1, right, color);
	fillrec(top, right - 1, bottom, right, color);
	fillrec(bottom - 1, left, bottom, right, color);
	fillrec(top, left, bottom, left + 1, color);
}
