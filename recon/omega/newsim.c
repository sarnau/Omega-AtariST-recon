#include "portab.h"
#include "commons.h"
#include "edsel.h"
#include "fileact.h"
#include "newsim.h"
#include "tmouse.h"
#include "wrtdsn.h"

VOID newsim()
{
	Tmouse(TG_ALWAYS, 3);
	edsel(0);
	if (fileact(2, simname, 4, wrtdsn, (BYTE)-1))
		edchg = FALSE;
}
