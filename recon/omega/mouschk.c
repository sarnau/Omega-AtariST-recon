#include "portab.h"

EXTERN WORD mouscry();			/* 0x2b6c8 */
EXTERN WORD mouscrx();			/* 0x2b6a8 */
EXTERN VOID moupos();			/* 0x2bb2e */

EXTERN BYTE gmleft;			/* 0x37338 */
EXTERN BYTE gmright;			/* 0x3712c */
EXTERN BYTE gmldown;			/* 0x3701e */
EXTERN BYTE gmrdown;			/* 0x37014 */
EXTERN BYTE gmldbl;			/* 0x37024 */
EXTERN BYTE gmrdbl;			/* 0x3701a */
EXTERN BYTE gmclick;			/* 0x37018 */
EXTERN WORD gmlrx;			/* 0x37348 */
EXTERN WORD gmlry;			/* 0x3734a */
EXTERN WORD gmldx;			/* 0x3733e */
EXTERN WORD gmldy;			/* 0x37340 */
EXTERN WORD gmlpy;			/* 0x37356 */
EXTERN WORD gmlpx;			/* 0x37354 */
EXTERN WORD gmrrx;			/* 0x37350 */
EXTERN WORD gmrry;			/* 0x37352 */
EXTERN WORD gmrdx;			/* 0x37342 */
EXTERN WORD gmrdy;			/* 0x37344 */
EXTERN WORD gmrpy;			/* 0x37366 */
EXTERN WORD gmrpx;			/* 0x37360 */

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
