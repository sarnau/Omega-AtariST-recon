/*
 * VWTOP.C - the tactical viewport's top row, at 0x204b0.
 */
#include "portab.h"
#include "commons.h"
#include "stdlib.h"
#include "vwtop.h"

WORD vwtop()
{
	return (max(currow - 4, -3));
}
