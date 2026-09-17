/*
 * DRWTNKS.C - draw every cybertank that is inside the tactical map's
 * viewport, at 0x21896.
 */
#include "portab.h"
#include "commons.h"
#include "drwtank.h"
#include "drwtnks.h"
#include "inview.h"
#include "tnkcur.h"

VOID drwtnks()
{
	WORD	i;

	for (i = 0; i < simcpu.numtank; i++) {
		tnkcur(i);
		if (inview(tnkrow, tnkcol))
			drwtank(tnkrow, tnkcol, tnkhul, tnkdir, i, 0);
	}
	return;
}
