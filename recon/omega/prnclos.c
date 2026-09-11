/*
 * PRNCLOS.C - close the printed report, at 0x23edc.
 */
#include "portab.h"

VOID endpage();
VOID prndone();

VOID prnclos()
{
	endpage();
	prndone();
}
