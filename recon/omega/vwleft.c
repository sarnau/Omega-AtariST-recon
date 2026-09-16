/*
 * VWLEFT.C - the tactical viewport's left column, at 0x20490.
 */
#include "portab.h"
#include "commons.h"
#include "stdlib.h"
#include "vwleft.h"

WORD vwleft()
{
	return (max(curcol - 4, -3));
}
