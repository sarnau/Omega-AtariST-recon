/*
 * VWLEFT.C - the tactical viewport's left column, at 0x20490.
 */
#include "portab.h"

EXTERN WORD max();			/* 0x30824 */

EXTERN BYTE curcol;			/* 0x39142 -- followed tank's column */

WORD vwleft()
{
	return (max(curcol - 4, -3));
}
