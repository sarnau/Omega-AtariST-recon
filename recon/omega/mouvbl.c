#include "portab.h"
#include "commons.h"
#include "kclick.h"
#include "moudraw.h"
#include "mouplot.h"
#include "mouvbl.h"
#include "sndidle.h"
#include "sndnote.h"

VOID mouvbl()
{
	WORD n;

	if (!gmhide && gmdrawn > 0)
	{
		n = gmdrawn;
		gmdrawn = 1;
		mourest();
		moudraw();
		gmdrawn = n;
	}
	vblidle = -1;
	idletim(shz200());
	vblidle = 0;
}

WORD mouscrx(x)
WORD x;
{
	if (iscolor)
		return (x >> 1);
	else
		return (x);
}

WORD mouscry(y)
WORD y;
{
	if (ismono)
		return (y);
	else
		return (y >> 1);
}
