#include "portab.h"

EXTERN WORD *drwaddr();			/* 0x2a1b8 */

EXTERN UWORD nplanes;			/* 0x3922c */
EXTERN UWORD linewds;			/* 0x390ce */

VOID bltread(dp, high, wide)
UWORD *dp;
WORD high;
WORD wide;
{
	register UWORD *sp;
	register UWORD *rp;
	register WORD i;

	sp = drwaddr();
	wide = wide >> 1;
	while (--high >= 0)
	{
		rp = sp;
		i = wide;
		while (--i >= 0)
		{
			*dp++ = *sp;
			sp += nplanes;
		}
		sp = rp + linewds;
	}
}
