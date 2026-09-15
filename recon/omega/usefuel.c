/*
 * USEFUEL.C - the simulator's costs and damage, at 0x185b4..0x18986.
 *
 * Four link a6 frames and no tail gap, 978 bytes: usefuel 0x185b4 (304),
 * tnkhurt 0x186e4 (200), hittnk 0x187ac (260) and hitfld 0x188b0 (214),
 * between the rts at 0x185b2 and the link at 0x18986 that opens committed
 * cansee.c.
 *
 *   usefuel()  takes three off the running tank's interpreter clock.  When
 *              the clock runs out it is refilled from cpuspd[] by the CPU
 *              part (doubled with the Energy Miser, tr_spcl[0]) and one
 *              unit of fuel -- register 18 -- is burnt.  The tank that
 *              burns its last unit drops its shield (60) and is booked dead
 *              exactly as simkill.c books it: out of tmlive[], onto the end
 *              of killist[], numlive down.
 *   tnkhurt(tank, reg, amt)  damages one register of one tank: the amount
 *              is shifted right by the chassis class table, randomised to
 *              1..amt, added to the register and capped at 100.  17 or 25
 *              reaching 100 sets register 61 (gone) if it is still clear.
 *   hittnk(row, col)  a round lands on a tank square.  The weapon's five
 *              rows of hitdmg[] are applied to registers 17 25 24 28 4 in
 *              turn, each shifted right by shldsft[weapon] when the target
 *              has its shield up.  A square with no live tank on it is
 *              reported through Error() and looked up again.
 *   hitfld(row, col)  a round lands on terrain.  Classes 6 and 2 are left
 *              alone; code 83 (a start base) becomes 84 and clears that
 *              side's strength word, 90 and 91 become 52, anything else
 *              becomes 79.  The base test is tnkmove.c's case 5 line for
 *              line.
 *
 * NAMES.  usefuel is spelled as the seven committed callers declare it and
 * tnkhurt as tnkmove.c declares it.  hittnk and hitfld are COINED; they
 * match committed dofire.c's provisional EXTERNs for 0x187ac and 0x188b0,
 * dofire() being their only caller.  Tables: cpuspd, tkclock, tkteams,
 * tmlive, killist, numlive, strty/strtx, terrtyp, fldmap as committed
 * modules spell them; clsred 0x32d0a, hitreg 0x32ef0, shldsft 0x32f16 and
 * hitdmg 0x32f7e are coined, cross-checked against the IBM port's
 * TankClassDamageReduction, WeaponShieldProtecionShift and HitDamageTable.
 *
 * FLAGS.  The base plus -9 -X -U -@leaidx -@memarra -@idx2d -@idxreg
 * -@idxstore -@idxthru -@idxfree -@vextop, and four NEW ones:
 *   -@idxtst   tst.w d(An,Dn.w) for tkclock[simcur] <= 0 at 0x185d8.
 *   -@idxsimp  -@idxstore/-@idxtst fold only a plain subscript:
 *              tkclock[simcur] -= 3 folds, tmlive[tkteams[simcur] & 15]--
 *              at 0x1869a is added up.
 *   -@idxaddb  an unscaled computed subscript is added up (clsred[.. - 1]
 *              at 0x18702) while shldsft[wpn] still folds.
 *   -@shfchar  a char shift count is not widened (0x18710, 0x18874).
 * -@idxfree is extended to a member array's base: movea.l 0(a0,d1.w),a0
 * at 0x186f4 indexes from the register the value is headed for.
 * c068 -j (the switch's jmp), as68 -x.
 */
#include "portab.h"

EXTERN WORD rand();			/* 0x15972 -- 0..n-1 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN WORD tnkhere();			/* 0x18c3a -- the live tank on a square, or -1 */
EXTERN VOID fldset();			/* 0x208b6 -- write one battlefield square */
EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */
EXTERN VOID INVSet();			/* 0x2ce54 -- set a tank's register */
EXTERN WORD min();			/* 0x30840 */

/* The cybertank record, as rdbatl.c, simexec.c and batlset.c have it. */
struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_wait;		/* 68 */
	BYTE	tr_depth;		/* 69 */
	BYTE	tr_reg[98];		/* 70 -- the OCPL variables */
	BYTE	tr_mem[2];		/* 168 */
};

/* The head of the 48-byte simulation status record, as batlset.c has it. */
struct sstat {
	WORD	ss_turn;		/* 0x392aa */
	WORD	ss_free;		/* 0x392ac */
	WORD	ss_team[2];		/* 0x392ae, the two sides' strength */
	WORD	ss_live;		/* 0x392b2 */
};

EXTERN BYTE clsred[];			/* 0x32d0a -- damage shift by chassis class */
EXTERN WORD cpuspd[];			/* 0x32eda -- what each CPU part is worth */
EXTERN BYTE hitreg[];			/* 0x32ef0 -- the five registers a hit damages */
EXTERN BYTE shldsft[];			/* 0x32f16 -- shield shift by weapon */
EXTERN BYTE terrtyp[];			/* 0x32f1e -- terrain code to class */
EXTERN BYTE hitdmg[][8];		/* 0x32f7e -- damage by row and weapon */
EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank being run */
EXTERN BYTE killist[];			/* 0x36eee -- the dead in the order they died */
EXTERN WORD simcur;			/* 0x36f02 -- its number */
EXTERN WORD tkclock[];			/* 0x36f04 -- each tank's interpreter clock */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in the roster */
EXTERN BYTE tkteams[];			/* 0x3901b -- team and place, a nibble each */
EXTERN BYTE strty[];			/* 0x39033 -- the teams' start rows */
EXTERN BYTE strtx[];			/* 0x39035 -- the teams' start columns */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230 -- each tank's block */
EXTERN BYTE simstat[];			/* 0x392aa -- the status record */
EXTERN WORD tmlive[];			/* 0x392ac -- live tanks per side */
EXTERN WORD numlive;			/* 0x392b2 -- live tanks in all */
EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

#define ss	((struct sstat *) simstat)

VOID usefuel()
{
	WORD	fuel;

	tkclock[simcur] -= 3;
	if (tkclock[simcur] <= 0) {
		tkclock[simcur] = cpuspd[curtnk->tr_part[2]];
		if (curtnk->tr_spcl[0])
			tkclock[simcur] = tkclock[simcur] << 1;
		fuel = curtnk->tr_reg[18] - 1;
		if (fuel <= 0 && curtnk->tr_reg[18]) {
			curtnk->tr_reg[60] = 0;
			tmlive[tkteams[simcur] & 15]--;
			killist[numtank - numlive] = simcur;
			numlive--;
			fuel = 0;
		}
		INVSet(simcur, 18, fuel);
	}
}

VOID tnkhurt(tank, reg, amt)
WORD	tank;
WORD	reg;
WORD	amt;
{
	amt >>= clsred[tnkptr[tank]->tr_part[0] - 1];
	amt = rand(amt) + 1;
	amt = min(100, amt + INVGet(tank, reg));
	INVSet(tank, reg, amt);
	if (amt >= 100 && (reg == 17 || reg == 25) && !INVGet(tank, 61))
		INVSet(tank, 61, 1);
}

VOID hittnk(row, col)
WORD	row;
WORD	col;
{
	WORD	tank;
	WORD	i;
	WORD	wpn;
	WORD	dmg;

	tank = tnkhere(row, col);
	if (tank < 0) {
		Error("Tank not found at %d %d %x", row, col, fldmap[row][col]);
		tank = tnkhere(row, col);
	}
	wpn = curtnk->tr_part[3] - 1;
	for (i = 0; i < 5; i++) {
		dmg = hitdmg[i][wpn];
		if (INVGet(tank, 60))
			dmg >>= shldsft[wpn];
		tnkhurt(tank, hitreg[i], dmg);
	}
}

VOID hitfld(row, col)
WORD	row;
WORD	col;
{
	WORD	t;
	WORD	sq;

	t = fldmap[row][col];
	if (terrtyp[t] == 6 || terrtyp[t] == 2)
		return;
	switch (t) {
	case 83:
		if (strty[0] == row && strtx[0] == col)
			ss->ss_team[0] = 0;
		else
			ss->ss_team[1] = 0;
		sq = 84;
		break;
	case 90:
	case 91:
		sq = 52;
		break;
	default:
		sq = 79;
		break;
	}
	fldset(row, col, sq);
}
