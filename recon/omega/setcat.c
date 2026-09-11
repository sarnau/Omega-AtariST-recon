#include "portab.h"

EXTERN VOID catbar();
EXTERN VOID lsttitl();
EXTERN VOID simclik();
EXTERN VOID fixmenu();

EXTERN WORD curfld;

VOID setcat(cat)
WORD cat;
{
	if (cat == 11 || curfld == 11)
		lsttitl(cat);
	if (cat != 10)
		simclik(6, -1);
	catbar(curfld);
	curfld = cat;
	catbar(curfld);
	fixmenu();
}
