#include "portab.h"

EXTERN LONG trap14();			/* 0x00064 -- crunts1.s: XBIOS, trap #14 */
EXTERN VOID mouhide();
EXTERN VOID mousave();
EXTERN VOID mourimg();
EXTERN VOID moudraw();

EXTERN BYTE scrshow;
EXTERN LONG scrdraw;
EXTERN LONG scralt;

VOID scrswap()
{
	scrflip();
}

VOID scrflip()
{
	LONG old;
	WORD msave[128];

	mouhide(-1, -1, -1, -1);
	mousave(msave);
	if (scrshow)
		trap14(5, scralt, scralt, -1);
	else
		trap14(5, scrdraw, scrdraw, -1);
	old = scrdraw;
	scrdraw = scralt;
	scralt = old;
	trap14(37);
	mourimg(msave);
	moudraw();
}
