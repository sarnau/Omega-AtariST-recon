#include "portab.h"
#include "commons.h"
#include "osbind.h"
#include "scrflip.h"
#include "scrsize.h"
#include "setpal.h"

VOID newpal(pal, speed)
BYTE *pal;
WORD speed;
{
	Vsync();
	setpal(pal);
	scrflip();
}

WORD scrhigh()
{
	return (ismono ? 400 : 200);
}
