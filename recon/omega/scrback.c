#include "portab.h"
#include "osbind.h"


EXTERN BYTE scrshow;			/* 0x36fbc -- which screen is the back buffer */

/*
 * scrback() -- the back-buffer flag.
 */
BYTE scrback()
{
	return (scrshow);
}

/*
 * setcolr(index, color) -- load one hardware palette entry.
 */
VOID setcolr(index, color)
BYTE index;
WORD color;
{
	Setcolor(index, (color >> 1) & 0x777);
}
