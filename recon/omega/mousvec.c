#include "portab.h"

EXTERN WORD gmousex;			/* 0x3736a */
EXTERN WORD gmousey;			/* 0x37028 */
EXTERN BYTE gmbutn;			/* 0x3701c */
EXTERN BYTE gmleft;			/* 0x37338 */
EXTERN BYTE gmright;			/* 0x3712c */
EXTERN BYTE gmldown;			/* 0x3701e */
EXTERN BYTE gmrdown;			/* 0x37014 */
EXTERN BYTE gmldbl;			/* 0x37024 */
EXTERN BYTE gmrdbl;			/* 0x3701a */
EXTERN WORD gmlpx;			/* 0x37354 */
EXTERN WORD gmlpy;			/* 0x37356 */
EXTERN WORD gmrpx;			/* 0x37360 */
EXTERN WORD gmrpy;			/* 0x37366 */
EXTERN WORD gmlrx;			/* 0x37348 */
EXTERN WORD gmlry;			/* 0x3734a */
EXTERN WORD gmrrx;			/* 0x37350 */
EXTERN WORD gmrry;			/* 0x37352 */
EXTERN WORD gmldx;			/* 0x3733e */
EXTERN WORD gmldy;			/* 0x37340 */
EXTERN WORD gmrdx;			/* 0x37342 */
EXTERN WORD gmrdy;			/* 0x37344 */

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
