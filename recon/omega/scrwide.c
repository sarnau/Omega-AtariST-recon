#include "portab.h"

EXTERN BYTE iscolor;			/* 0x392a6 -- low-resolution 4-plane colour screen */

/*
 * Screen width in pixels: 320 in low resolution, 640 otherwise.
 */
WORD scrwide()
{
	return(iscolor ? 320 : 640);
}

/*
 * Shift that turns a pixel count into a byte count -- eight pixels
 * live in one byte of a bitplane.
 */
WORD pixshft()
{
	return(3);
}
