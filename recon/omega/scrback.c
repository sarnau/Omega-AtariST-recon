#include "portab.h"
#include "osbind.h"
#include "scrback.h"
#include "scrinit.h"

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
