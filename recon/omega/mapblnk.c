/*
 * MAPBLNK.C - advance the tactical map's blink phase, at 0x22066.
 */
#include "portab.h"
#include "commons.h"
#include "drwblip.h"
#include "invget.h"
#include "mapblnk.h"
#include "timrd.h"
#include "tnkcur.h"
#include "tnkrec.h"

VOID mapblnk()
{
	WORD	i;

	if (timrd() < blinktm)
		return;
	blinktm = timrd() + 30;
	blink = 1 - blink;
	for (i = 0; i < simcpu.numtank; i++)
		if (INVGet(i, R_ISDEAD))
			drwblip(i);
	for (i = 0; i < simcpu.numtank; i++)
		if (!INVGet(i, R_ISDEAD))
			drwblip(i);
	drwblip(curtank);
}
