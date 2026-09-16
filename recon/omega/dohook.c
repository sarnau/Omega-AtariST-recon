/*
 * Call the menu hook, if one is installed.  At 0x22d52.
 */
#include "portab.h"
#include "dohook.h"
#include "setidle.h"

VOID dohook()
{
	if (idlefn)
		(*idlefn)();
}
