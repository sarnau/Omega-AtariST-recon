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

EXTERN WORD mouscry();
EXTERN WORD mouscrx();

EXTERN BYTE gmclick;
EXTERN BYTE gmldbl;
EXTERN BYTE gmrdbl;
EXTERN WORD gmldy;
EXTERN WORD gmldx;
EXTERN WORD gmrdy;
EXTERN WORD gmrdx;
EXTERN WORD gmousey;
EXTERN WORD gmousex;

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
