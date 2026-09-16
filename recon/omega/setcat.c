#include "portab.h"

EXTERN VOID fldbar();			/* 0x2591a -- fldbar.c */
EXTERN VOID lsttitl();			/* 0x259d6 */
EXTERN VOID simclik();			/* 0x25320 */
EXTERN VOID fixmenu();			/* 0x25d52 */

EXTERN WORD curfld;			/* 0x36fb6 */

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
