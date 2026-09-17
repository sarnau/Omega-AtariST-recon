#include "portab.h"
#include "kclick.h"
#include "moudraw.h"
#include "mouplot.h"
#include "mouvbl.h"
#include "string.h"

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
		memmove_src2dest(gmimage, mp, sizeof(gmimage));
		mouplot(gmsavey + gmouse[0], gmsavex + gmouse[1], 0);
	}
}
