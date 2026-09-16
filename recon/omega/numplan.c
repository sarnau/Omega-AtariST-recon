#include "portab.h"

EXTERN BYTE ismono;			/* 0x38f8a */
EXTERN BYTE iscolor;			/* 0x392a6 */

EXTERN WORD curplan;			/* 0x36fe6 */
EXTERN LONG drawadr;			/* 0x3af80 */

WORD numplan()
{
	return (ismono ? 1 : (iscolor ? 4 : 2));
}

VOID setplan(p)
WORD p;
{
	drawadr -= curplan + curplan;
	curplan = p & (ismono ? 0 : (iscolor ? 3 : 1));
	drawadr += curplan + curplan;
}
