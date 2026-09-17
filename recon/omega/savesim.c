/*
 * SAVESIM.C - the .SIM save entry point, at 0x2c9f0.
 *
 * Numbers the tanks within each of the two teams before writing: the low
 * nibble of a team byte is the team, the high nibble the tank's place in it,
 * so the two counters run independently over the same array.
 *
 * This is the module that needed -U.  The kit spills the right operand of a
 * compound assignment to the stack and pops it back; Origin's revision keeps
 * it in a register.  There is no <op>.w (sp)+,Dn anywhere in OMEGA.PRG -- or,
 * and, add and sub all scan to zero over the whole 199568 bytes -- so the
 * stack form is not this compiler's.  The destination address is arithmetic,
 * and arithmetic is done in a data register and moved across with movea.l:
 * moveaw into an address register appears 7 times in the whole image.
 */
#include "portab.h"
#include "commons.h"
#include "fileact.h"
#include "savesim.h"
#include "string.h"
#include "wrtsim.h"

BOOLEAN savesim()
{
	WORD i;
	WORD b;
	WORD c;

	i = 0;
	b = c = 1;
	while (i < simcpu.numtank) {
		if (simcpu.tkteams[i] == TEAM_1) {
			simcpu.tkteams[i] |= b << TM_PLACE;
			b++;
		}
		if (simcpu.tkteams[i] == TEAM_2) {
			simcpu.tkteams[i] |= c << TM_PLACE;
			c++;
		}
		i++;
	}
	memset(simcpu.tkranks, sizeof(simcpu.tkranks), 0);
	simcpu.numbatl = 0;
	return (fileact(DISK_USER, simname, FA_CREATE, wrtsim, (BYTE)-1));
}
