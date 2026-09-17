/*
 * DRWDISP.C - repaint the battle display in whichever view is selected,
 * at 0x2167c.
 *
 * simtxt (0x3387c) is defined in sndfx.c with the battlefield file's other
 * tables, ahead of sndfx's literal.  Its four strings follow tnkfire's
 * "Bad Shot" literal at 0x338fe..0x33924, which is this module's place in
 * the pool, so they are this module's data -- as named arrays, since a
 * table in another object has to name them.
 * COINED here: simsim (0x338fe), simin (0x3390a), simprog (0x3390e) and
 * simeval (0x33918), after simtxt.
 */
#include "portab.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "ctrtext.h"
#include "dialog.h"
#include "drwbeg.h"
#include "drwdisp.h"
#include "drwfld.h"
#include "drwshow.h"
#include "drwtnks.h"
#include "dspmode.h"
#include "fillrec.h"
#include "mapdraw.h"
#include "sndfx.h"

BYTE simsim[] = "SIMULATION";		/* 0x338fe */
BYTE simin[] = "IN";			/* 0x3390a */
BYTE simprog[] = "PROGRESS";		/* 0x3390e */
BYTE simeval[] = "EVALUATION";		/* 0x33918 */

VOID drwdisp()
{
	WORD i;
	WORD y;
	WORD mode;

	mode = dspmode();
	if (mode == DV_CLOSE) {
		drwfld(0, (BYTE) -1);
		drwtnks();
	} else if (mode == DV_FIGURES) {
		drwbeg();
		fillrec(AT(13), AT(8), AT(85), AT(80), CLR_BLACK);
		for (i = 0, y = AT(39); i < 3; i++, y += 8)
			ctrtext(y, AT(8), 72, INK(CLR_WHITE, CLR_BLACK),
				simtxt[(!i && simmode == SM_EVAL) ? 3 : i]);
		drwshow();
	} else {
		drwshow();
		mapdraw();
	}
}
