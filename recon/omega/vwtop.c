/*
 * VWTOP.C - the tactical viewport's top row, at 0x204b0.
 */
#include "portab.h"

EXTERN WORD max();

EXTERN BYTE currow;

WORD vwtop()
{
	return (max(currow - 4, -3));
}
