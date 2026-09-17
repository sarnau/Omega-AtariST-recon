#include "portab.h"
#include "coords.h"
#include "credits.h"
#include "fileact.h"
#include "omega.h"
#include "scrdiss.h"
#include "tdraw.h"
#include "tile.h"

#define CR_PICTURE	1	/* CREDITS.TLB, loaded into group 0 */
#include "tlib.h"
#include "tload.h"
#include "tmouse.h"
#include "tsave.h"

VOID credits()
{
	Tsetmap(credmap);
	TLoad(DISK_SYSTEM, "credits", TG_ALWAYS);
	setshow(0);
	Tdraw(AT(0), AT(0), TG_ALWAYS, CR_PICTURE);
	TPallette(TG_ALWAYS, 0, (BYTE)-1, 0);
	Tfree(TG_ALWAYS);
}
