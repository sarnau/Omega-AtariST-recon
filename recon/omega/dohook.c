/*
 * Call the menu hook, if one is installed.  At 0x22d52.
 */
#include "portab.h"

EXTERN WORD (*idlefn)();		/* 0x3398a -- setidle.c */

VOID dohook()
{
	if (idlefn)
		(*idlefn)();
}
