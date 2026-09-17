/*
 * PRNCLOS.C - close the printed report, at 0x23edc.
 */
#include "portab.h"
#include "endpage.h"
#include "prnclos.h"
#include "strlib.h"

VOID endpage();
VOID prndone();

VOID prnclos()
{
	endpage();
	prndone();
}
