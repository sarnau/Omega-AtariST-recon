/*
 * BATLSET.C - set the battlefield up for a new battle, at 0x1c120.
 *
 * One function, 878 bytes, between the rts at 0x1c11e and the frame at
 * 0x1c48e.  Two references, 0x04b44 and 0x06770, both in the screen
 * dispatcher far below, so this is an entry point and not a neighbour's
 * helper; 0x04b3c calls the loop at 0x1c0f6 (which writes 127 into all
 * fifteen entries of ss->ss_row, "no fixed square") immediately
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
 *	 3	drive type, 4 for part 10 and (n - 1) % 3 + 1 otherwise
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
 * The start square comes from ss->ss_row/ss_col, the 48-byte record
 * at 0x392aa that rdstat.c reads and wrtstat (0x1c944) writes; a row of
 * 64 or more means "no fixed square" and that tank goes to the random
 * placer at 0x21540 instead, which is the reading fldrnd.c already
 * records for this call site.  The team strengths and the turn counter
 * in the same record are reset here, and 0x1c46a copying numtank into
 * ss_live is the line rdstat.c names.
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

EXTERN VOID memset();			/* 0x308d4 -- memset(p, n, c) */
EXTERN VOID INVSet();			/* 0x2ce54 -- set one tank register */
EXTERN BYTE fldrnd();			/* 0x21540 -- a random free square */
EXTERN VOID fldocc();			/* 0x221e4 -- mark a square occupied */
EXTERN VOID clrdest();			/* 0x1bac6 -- registers 23/22 into 21/20 */
EXTERN VOID seltank();			/* 0x211ca -- make this tank the followed one */

/*
 * The cybertank record, 170 bytes, as rdbatl.c has it.  The two bytes at
 * 68 and 69 are scalars here, not padding: 68 is the wait counter the
 * battle loop decrements at 0x1c51e and the opcodes load with move.b
 * #n,68(a0), and 69 is the call depth 0x19b28 bumps and 0x1b192 drops.
 */
struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_wait;		/* 68 */
	BYTE	tr_depth;		/* 69 */
	BYTE	tr_reg[98];		/* 70 -- INVGet's register file */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

/*
 * The 48-byte simulation status record at 0x392aa, the one rdstat.c
 * reads whole and wrtstat writes.  ss_stop and ss_tick are named from
 * their use, not from any string: 0x1afe6 hands ss_stop to 0x19bcc and
 * 0x1c6e2 flips ss_tick once per pass.  ss_st1/ss_st2 are reset
 * together here, at 0x18ed8 and at 0x1c740, and what they hold is not
 * established.
 */
struct sstat {
	WORD	ss_turn;		/* 0x392aa, bumped once a pass at 0x1c4a2 */
	WORD	ss_free;		/* 0x392ac, tanks in no team */
	WORD	ss_team[2];		/* 0x392ae, tanks in team 1 and team 2 */
	WORD	ss_live;		/* 0x392b2 */
	WORD	ss_st1;			/* 0x392b4 */
	WORD	ss_st2;			/* 0x392b6 */
	BYTE	ss_stop;		/* 0x392b8 */
	BYTE	ss_tick;		/* 0x392b9 */
	BYTE	ss_row[16];		/* 0x392ba, 64 or more means "no square" */
	BYTE	ss_col[16];		/* 0x392ca */
};

EXTERN struct tnkrec *tnkptr[];		/* 0x39230 -- each tank's block */
EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank being run */
EXTERN BYTE simstat[];			/* 0x392aa -- rdstat.c's and wrtstat.c's name */

#define ss	((struct sstat *) simstat)
EXTERN BYTE numtank;			/* 0x38f90, entries in tkteams */
EXTERN BYTE tkteams[];			/* 0x3901b, team and place, a nibble each */
EXTERN BYTE strty[];			/* 0x39033 */
EXTERN BYTE strtx[];			/* 0x39035 */
EXTERN WORD tkclock[];			/* 0x36f04 -- each tank's interpreter clock */
EXTERN WORD cpuspd[];			/* 0x32eda -- what each CPU part is worth */

BYTE batlset()
{
	WORD	i;
	WORD	n;

	ss->ss_free = ss->ss_team[0] = ss->ss_team[1] = 0;
	i = 0;
	while (i < numtank) {
		curtnk = tnkptr[i];
		curtnk->tr_pc = curtnk->tr_mem;
		curtnk->tr_wait = 0;
		curtnk->tr_depth = 0;
		n = curtnk->tr_reg[40];
		memset(curtnk->tr_reg, 98, 0);
		curtnk->tr_reg[40] = n;
		if (ss->ss_row[i] < 64) {
			INVSet(i, 23, ss->ss_row[i]);
			INVSet(i, 22, ss->ss_col[i]);
			fldocc(ss->ss_row[i], ss->ss_col[i]);
		} else if (!fldrnd(i))
			return (FALSE);
		n = curtnk->tr_part[4];
		if (n == 10)
			curtnk->tr_reg[3] = 4;
		else
			curtnk->tr_reg[3] = (n - 1) % 3 + 1;
		curtnk->tr_reg[2] = n < 4 ? 20 : n < 7 ? 35 : 50;
		curtnk->tr_reg[18] = curtnk->tr_part[1] * 10;
		tkclock[i] = cpuspd[curtnk->tr_part[2]];
		clrdest();
		curtnk->tr_reg[26] = (tkteams[i] >> 4) & 15;
		curtnk->tr_reg[27] = curtnk->tr_part[3];
		if (curtnk->tr_spcl[2])
			curtnk->tr_reg[37] = 4;
		if (curtnk->tr_spcl[6])
			curtnk->tr_reg[38] = 4;
		if (tkteams[i]) {
			n = (tkteams[i] & 15) - 1;
			curtnk->tr_reg[58] = strty[n];
			curtnk->tr_reg[57] = strtx[n];
			ss->ss_team[n]++;
			curtnk->tr_reg[64] = 1;
		} else
			ss->ss_free++;
		i++;
	}
	ss->ss_stop = 0;
	seltank(0, 0);
	ss->ss_live = numtank;
	ss->ss_turn = 0;
	ss->ss_st1 = ss->ss_st2 = 0;
	ss->ss_tick = 0;
	return ((BYTE) -1);
}
