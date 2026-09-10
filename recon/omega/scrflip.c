#include "portab.h"

EXTERN LONG _xbios();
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
		_xbios(5, scralt, scralt, -1);
	else
		_xbios(5, scrdraw, scrdraw, -1);
	old = scrdraw;
	scrdraw = scralt;
	scralt = old;
	_xbios(37);
	mourimg(msave);
	moudraw();
}
