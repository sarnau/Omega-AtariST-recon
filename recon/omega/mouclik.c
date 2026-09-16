/*
 * MOUCLIK.C - the two mouse-position readers at 0x2ba7e.
 *
 * moupos() hands back where the mouse is now, both coordinates run through
 * the resolution scalers.  mouclik() starts from that answer and then, if a
 * click is still waiting to be picked up, overwrites it with the position the
 * button was released at and marks that click consumed, so the same click is
 * reported only once.  gmclick says which button's record to look at.  A
 * click that has already been taken reports FALSE and leaves the current
 * position in place.
 */
#include "portab.h"

EXTERN WORD mouscry();			/* 0x2b6c8 */
EXTERN WORD mouscrx();			/* 0x2b6a8 */

EXTERN BYTE gmclick;			/* 0x37018 */
EXTERN BYTE gmldbl;			/* 0x37024 */
EXTERN BYTE gmrdbl;			/* 0x3701a */
EXTERN WORD gmldy;			/* 0x37340 */
EXTERN WORD gmldx;			/* 0x3733e */
EXTERN WORD gmrdy;			/* 0x37344 */
EXTERN WORD gmrdx;			/* 0x37342 */
EXTERN WORD gmousey;			/* 0x37028 */
EXTERN WORD gmousex;			/* 0x3736a */

BYTE mouclik(yp, xp)
WORD *yp;
WORD *xp;
{
	moupos(yp, xp);
	if (gmclick == 0) {
		if (gmldbl)
			return(0);
		*yp = mouscry(gmldy);
		*xp = mouscrx(gmldx);
		gmldbl = -1;
		return((BYTE)-1);
	} else {
		if (gmrdbl)
			return(0);
		*yp = mouscry(gmrdy);
		*xp = mouscrx(gmrdx);
		gmrdbl = -1;
		return((BYTE)-1);
	}
}

VOID moupos(yp, xp)
WORD *yp;
WORD *xp;
{
	*yp = mouscry(gmousey);
	*xp = mouscrx(gmousex);
}
