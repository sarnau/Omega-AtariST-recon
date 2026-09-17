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
#include "commons.h"
#include "fileact.h"
#include "loadsim.h"
#include "rdsim.h"
#include "string.h"

VOID loadsim()
{
	WORD i;

	if (!fileact(DISK_USER, simname, FA_READ, rdsim, (BYTE)-1))
		memset(&simcpu, sizeof(simcpu), 0);
	else {
		i = 0;
		while (i < simcpu.numtank) {
			simcpu.tkteams[i] &= TM_TEAM;
			i++;
		}
	}
}
