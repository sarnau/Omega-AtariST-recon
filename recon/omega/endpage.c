/*
 * ENDPAGE.C - finish the current printer page, at 0x23ef0.
 */
#include "portab.h"
#include "endpage.h"
#include "prnopen.h"
#include "skip.h"

VOID skip();

VOID endpage()
{
	if (prnline)
		skip(66 - prnline);
}
