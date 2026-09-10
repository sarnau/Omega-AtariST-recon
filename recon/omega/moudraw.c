#include "portab.h"

EXTERN VOID memmove_src2dest();
EXTERN VOID mouplot();
EXTERN WORD mouscrx();
EXTERN WORD mouscry();

EXTERN BYTE gmouse[];
EXTERN BYTE gmimage[];
EXTERN WORD gmhide;
EXTERN WORD gmdrawn;
EXTERN WORD gmousex;
EXTERN WORD gmousey;
EXTERN WORD gmsavex;
EXTERN WORD gmsavey;

VOID moudraw()
{
	if (gmhide)
		gmhide--;
	else
	{
		if (gmdrawn == 0)
			mouplot(mouscry(gmousey), mouscrx(gmousex), (BYTE)-1);
		gmdrawn++;
	}
}

VOID mousave(mp)
WORD *mp;
{
	if (gmdrawn > 0)
	{
		memmove_src2dest(gmimage, mp, 256);
		mouplot(gmsavey + gmouse[0], gmsavex + gmouse[1], 0);
	}
}
