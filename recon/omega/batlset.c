/*
 * BATLSET.C - set the battlefield up for a new battle, at 0x1c120.
 *
 * One function, 878 bytes, between the rts at 0x1c11e and the frame at
 * 0x1c48e.  Two references, 0x04b44 and 0x06770, both in the screen
 * dispatcher far below, so this is an entry point and not a neighbour's
 * helper; 0x04b3c calls the loop at 0x1c0f6 (which writes 127 into all
 * fifteen entries of simstat.posrow, "no fixed square") immediately
 * before calling here, and 0x04b48 tests the result and puts up
 * "Invalid Battlefield" (0x310a6) when it is zero.  That failure can
 * only come from fldrnd(), which is why the name is batl*, the family
 * rdbatl/batltot/batlcur already use.
 *
 * For each tank of the roster it points the tank's program counter at
 * its own code area, wipes the 98-byte register file -- keeping
 * register 40, which is the one thing that survives a battle -- puts
 * the tank on the field, and derives the registers the tank's parts
 * decide:
 *
 *	 3	scanner angle, 4 for scanner 10 and (n - 1) % 3 + 1 otherwise
 *	 2	20/35/50 by the same part, in three bands
 *	18	part 1 times ten
 *	26	the high nibble of tkteams[i], the tank's place
 *	27	part 3
 *	37	4 if the tank carries special item 2
 *	38	4 if it carries special item 6
 *	58/57	the team's start row/column, for a tank in a team
 *	64	1, likewise
 *
 * and hands its interpreter clock the speed its CPU part is worth,
 * cpuspd[] at 0x32eda -- eleven words, 0 159 116 95 116 159 95 116 159
 * 116 159 -- which is the same table the interpreter's own refill at
 * 0x185f2 reads.  tkclock[] at 0x36f04 is that clock: 0x185c6 takes
 * three off it per step and 0x185dc refills it from cpuspd[] when it
 * runs out, so this is the initial fill.
 *
 * The start square comes from simstat.posrow/poscol, the 48-byte record
 * at 0x392aa that rdstat.c reads and wrtstat (0x1c944) writes; a row of
 * 64 or more means "no fixed square" and that tank goes to the random
 * placer at 0x21540 instead, which is the reading fldrnd.c already
 * records for this call site.  The team strengths and the turn counter
 * in the same record are reset here, and 0x1c46a copying numtank into
 * simstat.numlive is the line rdstat.c names.
 *
 * clrdest() at 0x1bac6 copies registers 23 and 22 into 21 and 20 -- the
 * DESTINATION row and column, not a previous position: 0x1af3c writes that
 * pair as the current square plus a compass delta times a distance, so this
 * stops the tank by making its destination the square it stands on; the interpreter calls it from five sites of
 * its own (0x1bbca, 0x1bd18, 0x1be0e, 0x1be90, 0x1bf78) so it is a
 * shared routine, not this module's.
 *
 * curtnk at 0x36eea is the interpreter's own "tank being run" pointer,
 * a pointer variable in bss reloaded at every single use -- 260 sites
 * between 0x183cc and 0x1c6a0.  It is the first global pointer in the
 * corpus used as a struct base, which is what -@globptr is for.
 *
 * The module emits no .data at all, so it owns none of 0x3300c..0x3306f.
 */
#include "portab.h"
#include "batlset.h"
#include "clrdest.h"
#include "commons.h"
#include "fldocc.h"
#include "fldrnd.h"
#include "invget.h"
#include "operand.h"
#include "seltank.h"
#include "status.h"
#include "string.h"
#include "tnkrec.h"

BYTE batlset()
{
	WORD	i;
	WORD	n;

	simstat.tmlive[TEAM_NONE] = simstat.tmlive[TEAM_1] =
	    simstat.tmlive[TEAM_2] = 0;
	i = 0;
	while (i < simcpu.numtank) {
		curtnk = tnkptr[i];
		curtnk->tr_pc = curtnk->tr_mem;
		curtnk->tr_wait = 0;
		curtnk->tr_depth = 0;
		n = curtnk->tr_reg[R_WINS];
		memset(curtnk->tr_reg, NREG, 0);
		curtnk->tr_reg[R_WINS] = n;
		if (simstat.posrow[i] < MAPSIZE) {
			INVSet(i, R_TANKY, simstat.posrow[i]);
			INVSet(i, R_TANKX, simstat.poscol[i]);
			fldocc(simstat.posrow[i], simstat.poscol[i]);
		} else if (!fldrnd(i))
			return (FALSE);
		n = curtnk->tr_part[PART_SCANNER];
		if (n == 10)
			curtnk->tr_reg[R_SCANANGLE] = 4;
		else
			curtnk->tr_reg[R_SCANANGLE] = (n - 1) % 3 + 1;
		curtnk->tr_reg[R_SCANRANGE] = n < 4 ? 20 : n < 7 ? 35 : 50;
		curtnk->tr_reg[R_FUELLEVEL] = curtnk->tr_part[PART_FUEL] * 10;
		tkclock[i] = cpuspd[curtnk->tr_part[PART_DRIVE]];
		clrdest();
		curtnk->tr_reg[R_TANKNUM] = PLACEOF(i) & TM_TEAM;
		curtnk->tr_reg[R_TANKWEAPON] = curtnk->tr_part[PART_WEAPON];
		if (curtnk->tr_spcl[SI_REPAIR])
			curtnk->tr_reg[R_KITSLEFT] = 4;
		if (curtnk->tr_spcl[SI_LAUNCHER])
			curtnk->tr_reg[R_REMOTESLEFT] = 4;
		if (simcpu.tkteams[i]) {
			n = TEAMOF(i) - 1;
			curtnk->tr_reg[R_ALLYHQY] = simcpu.strty[n];
			curtnk->tr_reg[R_ALLYHQX] = simcpu.strtx[n];
			(&simstat.tmlive[1])[n]++;
			curtnk->tr_reg[R_COMMLINK] = 1;
		} else
			simstat.tmlive[TEAM_NONE]++;
		i++;
	}
	simstat.simkey = 0;
	seltank(0, 0);
	simstat.numlive = simcpu.numtank;
	simstat.stalltm = 0;
	simstat.delrow = simstat.delcol = 0;
	simstat.simflip = 0;
	return ((BYTE) -1);
}
