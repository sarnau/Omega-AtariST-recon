#include "portab.h"
#include "commons.h"
#include "editor.h"
#include "edsel.h"
#include "fileact.h"
#include "newsim.h"
#include "tmouse.h"
#include "wrtdsn.h"

VOID newsim()
{
	Tmouse(TG_ALWAYS, PTR_BUSY);
	edsel(EB_TEXT);
	if (fileact(DISK_USER, simname, FA_CREATE, wrtdsn, (BYTE)-1))
		edchg = FALSE;
}
