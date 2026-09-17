#include "portab.h"
#include "commons.h"
#include "keyget.h"
#include "scrrect.h"
#include "scrsize.h"
#include "scrwide.h"
#include "stdlib.h"

VOID scrfull()
{
	cliptop = cliplft = 0;
	clipbot = scrhigh();
	cliprgt = scrwide();
}

VOID scrrect(y1, x1, y2, x2)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
{
	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	cliptop = max(cliptop, y1);
	cliplft = max(cliplft, x1);
	clipbot = min(clipbot, y2);
	cliprgt = min(cliprgt, x2);
	if (cliptop >= clipbot || cliplft >= cliprgt)
		cliptop = cliplft = clipbot = cliprgt = 0;
}
