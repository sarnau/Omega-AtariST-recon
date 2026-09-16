#include "portab.h"

EXTERN LONG trap14();			/* 0x00064 -- crunts1.s: XBIOS, trap #14 */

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
	trap14(7, index, (color >> 1) & 0x777);
}
