#include "portab.h"

EXTERN VOID memmove_src2dest();			/* 0x30894 */
EXTERN VOID mouplot();			/* 0x2b1ac */
EXTERN WORD mouscrx();			/* 0x2b6a8 */
EXTERN WORD mouscry();			/* 0x2b6c8 */

EXTERN BYTE gmouse[];			/* 0x37134 */
EXTERN BYTE gmimage[];			/* 0x3702c */
EXTERN WORD gmhide;			/* 0x37016 */
EXTERN WORD gmdrawn;			/* 0x3733a */
EXTERN WORD gmousex;			/* 0x3736a */
EXTERN WORD gmousey;			/* 0x37028 */
EXTERN WORD gmsavex;			/* 0x37358 */
EXTERN WORD gmsavey;			/* 0x37012 */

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
