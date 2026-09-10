#include "portab.h"

EXTERN WORD mouscry();
EXTERN WORD mouscrx();
EXTERN VOID moupos();

EXTERN BYTE gmleft;
EXTERN BYTE gmright;
EXTERN BYTE gmldown;
EXTERN BYTE gmrdown;
EXTERN BYTE gmldbl;
EXTERN BYTE gmrdbl;
EXTERN BYTE gmclick;
EXTERN WORD gmlrx;
EXTERN WORD gmlry;
EXTERN WORD gmldx;
EXTERN WORD gmldy;
EXTERN WORD gmlpy;
EXTERN WORD gmlpx;
EXTERN WORD gmrrx;
EXTERN WORD gmrry;
EXTERN WORD gmrdx;
EXTERN WORD gmrdy;
EXTERN WORD gmrpy;
EXTERN WORD gmrpx;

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
