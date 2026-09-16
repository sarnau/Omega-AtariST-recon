#include "portab.h"
#include "credits.h"
#include "omega.h"
#include "scrdiss.h"
#include "tdraw.h"
#include "tlib.h"
#include "tload.h"
#include "tmouse.h"
#include "tsave.h"

VOID credits()
{
	Tsetmap(credmap);
	TLoad(0, "credits", 0);
	setshow(0);
	Tdraw(8000, 8000, 0, 1);
	TPallette(0, 0, (BYTE)-1, 0);
	Tfree(0);
}
