#include "portab.h"
#include "kclick.h"
#include "mouclik.h"
#include "mouschk.h"
#include "mouvbl.h"

WORD mouschk(mask, yp, xp)
BYTE mask;
WORD *yp;
WORD *xp;
{
	if ((mask & 1) && !gmleft)
	{
		if (!gmldown)
		{
			gmldx = gmlrx;
			gmldy = gmlry;
			gmldbl = 0;
		}
		else
			gmldbl = -1;
		*yp = mouscry(gmlpy);
		*xp = mouscrx(gmlpx);
		gmleft = -1;
		gmclick = 0;
		return(1);
	}
	else if ((mask & 2) && !gmright)
	{
		if (!gmrdown)
		{
			gmrdx = gmrrx;
			gmrdy = gmrry;
			gmrdbl = 0;
		}
		else
			gmrdbl = -1;
		*yp = mouscry(gmrpy);
		*xp = mouscrx(gmrpx);
		gmright = -1;
		gmclick = 1;
		return(2);
	}
	moupos(yp, xp);
	return(0);
}
