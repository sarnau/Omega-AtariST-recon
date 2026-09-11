/*
 * ENDPAGE.C - finish the current printer page, at 0x23ef0.
 */
#include "portab.h"

EXTERN WORD prnline;

VOID skip();

VOID endpage()
{
	if (prnline)
		skip(66 - prnline);
}
