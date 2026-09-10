#include "portab.h"

EXTERN VOID moudsp();

EXTERN WORD gmdrawn;
EXTERN BYTE gmimage[];

VOID mourimg(mp)
WORD *mp;
{
	if (gmdrawn > 0)
		moudsp(FALSE, mp ? mp : gmimage);
}
