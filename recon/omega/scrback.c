#include "portab.h"

EXTERN LONG _xbios();

EXTERN BYTE scrshow;			/* which screen is the back buffer */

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
	_xbios(7, index, (color >> 1) & 0x777);
}
