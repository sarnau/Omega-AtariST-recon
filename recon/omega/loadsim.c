/*
 * LOADSIM.C - the .SIM load entry point, at 0x24fb4.
 *
 * The mirror of savesim() at 0x2c9f0: the sim/tank menu at 0x25a64 runs the
 * load file selector for case 4 and calls this when it comes back with a
 * name.  fileact() takes 0 as the mode where savesim passes 4, and rdsim()
 * at 0x24f8c is wrtsim()'s twin -- one Fread of the whole 272-byte image,
 * true only on a full-length read.
 *
 * A failed load leaves the image half read, so the whole 272 bytes are
 * cleared; numtank is simcpu[0], so that is also what empties the roster.
 * On success the high nibble savesim() packed into each team byte -- the
 * tank's place within its team -- is thrown away again and only the team
 * number kept, which is what the rest of the screen reads.
 */
#include "portab.h"

EXTERN VOID memset();			/* 0x308d4 */
EXTERN BOOLEAN fileact();			/* 0x2caec */
EXTERN BOOLEAN rdsim();			/* 0x24f8c */

EXTERN BYTE numtank;			/* 0x38f90, entries in tkteams -- simcpu[0] */
EXTERN BYTE tkteams[];			/* 0x3901b, the team owning each tank */
EXTERN BYTE simcpu[];			/* 0x38f90, the 272-byte simulation image */
EXTERN BYTE simname[];			/* 0x38eb2, the name the selector filled in */

VOID loadsim()
{
	WORD i;

	if (!fileact(2, simname, 0, rdsim, (BYTE)-1))
		memset(simcpu, 272, 0);
	else {
		i = 0;
		while (i < numtank) {
			tkteams[i] &= 15;
			i++;
		}
	}
}
