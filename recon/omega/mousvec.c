#include "portab.h"

EXTERN WORD gmousex;
EXTERN WORD gmousey;
EXTERN BYTE gmbutn;
EXTERN BYTE gmleft;
EXTERN BYTE gmright;
EXTERN BYTE gmldown;
EXTERN BYTE gmrdown;
EXTERN BYTE gmldbl;
EXTERN BYTE gmrdbl;
EXTERN WORD gmlpx;
EXTERN WORD gmlpy;
EXTERN WORD gmrpx;
EXTERN WORD gmrpy;
EXTERN WORD gmlrx;
EXTERN WORD gmlry;
EXTERN WORD gmrrx;
EXTERN WORD gmrry;
EXTERN WORD gmldx;
EXTERN WORD gmldy;
EXTERN WORD gmrdx;
EXTERN WORD gmrdy;

VOID mousvec(p)
BYTE *p;
{
	BYTE b;

	b = *p++;
	gmousex += *p++;
	if (gmousex < 0)
		gmousex = 0;
	else if (gmousex > 639)
		gmousex = 639;
	gmousey += *p;
	if (gmousey < 0)
		gmousey = 0;
	else if (gmousey > 399)
		gmousey = 399;
	if ((b & 2) && !(gmbutn & 2))
	{
		gmlpx = gmousex;
		gmlpy = gmousey;
		gmleft = 0;
		gmldown = -1;
	}
	else if (!(b & 2) && (gmbutn & 2))
	{
		gmlrx = gmousex;
		gmlry = gmousey;
		gmldown = 0;
		if (gmldbl)
		{
			gmldx = gmousex;
			gmldy = gmousey;
			gmldbl = 0;
		}
	}
	if ((b & 1) && !(gmbutn & 1))
	{
		gmrpx = gmousex;
		gmrpy = gmousey;
		gmright = 0;
		gmrdown = -1;
	}
	else if (!(b & 1) && (gmbutn & 1))
	{
		gmrrx = gmousex;
		gmrry = gmousey;
		gmrdown = 0;
		if (gmrdbl)
		{
			gmrdx = gmousex;
			gmrdy = gmousey;
			gmrdbl = 0;
		}
	}
	gmbutn = b;
}
