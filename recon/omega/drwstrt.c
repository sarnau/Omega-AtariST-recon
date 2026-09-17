/*
 * DRWSTRT.C - mark both teams' start squares on the battlefield, at 0x2220a.
 */
#include "portab.h"
#include "commons.h"
#include "drwstrt.h"
#include "fldxy.h"
#include "inview.h"
#include "tdraw.h"

VOID drwstrt()
{
	WORD y;
	WORD x;
	WORD sy;
	WORD sx;
	WORD i;

	for (i = 0; i < 2; i++) {
		y = simcpu.strty[i];
		x = simcpu.strtx[i];
		if (y && x && inview(y, x)) {
			fldxy(y, x, &sy, &sx);
			Tdraw(sy, sx, TG_TERRAIN, TR_HQ);
		}
	}
}
