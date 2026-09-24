#include "portab.h"
#include "commons.h"
#include "moudraw.h"
#include "mouhide.h"
#include "mourimg.h"
#include "osbind.h"
#include "scrflip.h"
#include "scrinit.h"

VOID scrswap()
{
	scrflip();
}

VOID scrflip()
{
	LONG old;
	WORD msave[128];

	moufreeze();
	mousave(msave);
	if (scrshow)
		Setscreen(scralt, scralt, -1);
	else
		Setscreen(scrdraw, scrdraw, -1);
	old = scrdraw;
	scrdraw = scralt;
	scralt = old;
	Vsync();
	mourimg(msave);
	moudraw();
}
