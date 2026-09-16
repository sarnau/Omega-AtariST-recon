#include "portab.h"
#include "fixmenu.h"
#include "fldbar.h"
#include "lsttitl.h"
#include "setcat.h"
#include "simclik.h"
#include "simset.h"

VOID setcat(cat)
WORD cat;
{
	if (cat == 11 || curfld == 11)
		lsttitl(cat);
	if (cat != 10)
		simclik(6, -1);
	fldbar(curfld);
	curfld = cat;
	fldbar(curfld);
	fixmenu();
}
