#include "portab.h"

EXTERN VOID moudsp();			/* 0x2b0c6 */

EXTERN WORD gmdrawn;			/* 0x3733a */
EXTERN BYTE gmimage[];			/* 0x3702c */

VOID mourimg(mp)
WORD *mp;
{
	if (gmdrawn > 0)
		moudsp(FALSE, mp ? mp : gmimage);
}
