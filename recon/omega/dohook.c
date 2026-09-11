/*
 * Call the menu hook, if one is installed.  At 0x22d52.
 */
#include "portab.h"

EXTERN VOID (*mnuhook)();

VOID dohook()
{
	if (mnuhook)
		(*mnuhook)();
}
