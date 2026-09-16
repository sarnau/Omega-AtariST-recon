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
	if (cat == SS_FIELD || curfld == SS_FIELD)
		lsttitl(cat);
	if (cat != SS_OTHERS)
		simclik(SS_FILES, -1);
	fldbar(curfld);
	curfld = cat;
	fldbar(curfld);
	fixmenu();
}
