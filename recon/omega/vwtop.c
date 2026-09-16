/*
 * VWTOP.C - the tactical viewport's top row, at 0x204b0.
 */
#include "portab.h"

EXTERN WORD max();			/* 0x30824 */

EXTERN BYTE currow;			/* 0x390e2 */

WORD vwtop()
{
	return (max(currow - 4, -3));
}
