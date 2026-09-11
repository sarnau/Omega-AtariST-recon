/*
 * DRWDISP.C - repaint the battle display in whichever view is selected,
 * at 0x2167c.
 */
#include "portab.h"

EXTERN WORD dspmode();			/* 0x202ca */
EXTERN VOID drwfld();			/* 0x2059e */
EXTERN VOID drwtnks();			/* 0x21896 */
EXTERN VOID drwbeg();			/* 0x20470 */
EXTERN VOID drwshow();			/* 0x2044a */
EXTERN VOID mapdraw();			/* 0x21dee */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID ctrtext();			/* 0x23a5e */

EXTERN WORD simmode;			/* 0x3927a */

BYTE *simtxt[4] = {
	"SIMULATION", "IN", "PROGRESS", "EVALUATION"
};

VOID drwdisp()
{
	WORD i;
	WORD y;
	WORD mode;

	mode = dspmode();
	if (mode == 0) {
		drwfld(0, (BYTE) -1);
		drwtnks();
	} else if (mode == 1) {
		drwbeg();
		fillrec(8013, 8008, 8085, 8080, 0);
		for (i = 0, y = 8039; i < 3; i++, y += 8)
			ctrtext(y, 8008, 72, 1,
				simtxt[(!i && simmode == 2) ? 3 : i]);
		drwshow();
	} else {
		drwshow();
		mapdraw();
	}
}
