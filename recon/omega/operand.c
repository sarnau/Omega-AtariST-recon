/*
 * OPERAND.C - the interpreter's operand fetch and store, at 0x18392..0x185b4.
 *
 * Four link a6 frames and no tail gap, 546 bytes:
 *
 *   0x18392  opval   114  one value operand off the p-code stream
 *   0x18404  opset    70  store into a variable, clamped 0..100
 *   0x1844a  oplab   186  one two-byte label operand, range-checked
 *   0x18504  oprel   176  apply a relational operator code 0..5
 *
 * DATA.  722 bytes at 0x32cf2..0x32fc4: the interpreter's tables, then the
 * one literal.  Nothing lies between posset.c's literals and these, so the
 * tables are this file's: mvcost, cpuadj, amphib and terrtyp (tnkmove.c's
 * names), clsred, hitreg, shldsft and hitdmg (usefuel.c's), distreg
 * (tnkdist.c's, which defined it itself and so could not be placed),
 * optab (simexec.c's; each slot names the handler the tree already calls
 * by that address), cpuspd (batlset.c's) and simdcol/simdrow (branch.c's).
 * mvcost, cpuadj and amphib have one entry per chassis or CPU choice, 11,
 * and a pad byte; clsred has one per chassis class, 10.
 *
 * None of the four names is coined here.  opval is spelled by eleven
 * committed files, opset by asgops.c, oprel by ifrange.c and ifops.c, and
 * oplab by branch.c -- whose own choice is attested by the binary's string
 * "Lab 0x%x/0x%x tnk %d off 0x%x" at 0x32fa6, which this oplab prints.
 *
 * opval.  An operand byte with bit 7 clear is a literal, sign-extended.
 * With bit 7 set the low seven bits name a register: 48 and up are
 * tr_reg[n - 48], below 48 they are tr_reg[66 + n].  (asgops.c's store
 * side masks the destination to 0..31 and adds the same 66, so the
 * variables 0..31 live at tr_reg[66..97] and 48.. reach tr_reg[0..].)
 *
 * opset.  Clamp to 0..100 and store into tr_reg[66 + (reg & 31)].
 *
 * oplab.  High byte then low byte, each masked to 255.  The low 14 bits are
 * checked against the size of the tank's program -- (&tnkptr[1])[simcur] less
 * tr_mem -- and a label past the end is reported through Error() with the
 * program size, the tank number (1-based) and simpc's offset.  The label
 * comes back unmasked, so branch.c still sees bit 15.
 *
 * oprel.  Both operands masked to a byte, then a switch on the operator:
 * == != < > >= <=, each `return a OP b;', and 0 for anything else.
 *
 * SHAPES THAT CARRY BYTES.
 *   `v = *simpc++' into a WORD and `if (v & 0x80)' -- asgops.c's idiom.
 *   `66 + v', constant first: move #66,d0 / add -2(a6),d0.
 *   The pointer differences are cast (WORD): simexec.c's own spelling of
 *   `simpc - curtnk->tr_mem' in its Error() call, and the push is a word.
 *   (&tnkptr[1])[simcur], the block's end, is a struct tnkrec *, so it is
 *   cast (BYTE *).  -9 folds the +4 into the lea, as the image has it.
 *
 * FLAGS.  c068 -s -Z; c168 -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O
 * -R -I -@memarra -@idxreg -@relnr -U -@asgadd -@relltoi -9 (the region's base
 * minus -q); as68 -j -k -q -r -m -g -c; optimize -r -x -a.
 *   c068 -Z   oprel's switch opens cmp #0,d0, not tst.
 *   as68 -c   oprel's case bodies keep word branches across the case labels.
 *   -q OFF    opset evaluates `66 + (reg & 31)' left first (move #66,d1
 *             before move 8(a6),d2); -q reverses them.
 *   -@memarra tr_reg[k] through curtnk: lea 70(a0),a0 / 0(a0,d0.w).
 *   -@idxreg  (&tnkptr[1])[simcur]: move.l 0(a0,d1.w),d1 rather than ext.l/add.l.
 *   -@relnr   oplab's compare computes the long right side into d1 first.
 *   -U        opset's destination address is added up in a data register.
 * TWO NEW FLAGS, both off by default, both measured inert on all 300
 * committed objects when forced on (see the report):
 *   -@asgadd  opset: ct_asgidx declines an indexed destination whose
 *             subscript needs a second register, so the store is
 *             ext.l d1 / add.l a0,d1 / movea.l d1,a0 / move.b d0,(a0).
 *   -@relltoi oplab: a relational keeps a LONG2I on its right operand, so
 *             `w >= (WORD)(p - q)' is cmp.w with no ext.l on w.
 */
#include "portab.h"
#include "asgops.h"
#include "branch.h"
#include "comlink.h"
#include "commons.h"
#include "fireops.h"
#include "ifkey.h"
#include "ifnot.h"
#include "ifobj.h"
#include "ifobstr.h"
#include "ifops.h"
#include "ifrange.h"
#include "ifscan.h"
#include "jamscan.h"
#include "launscn.h"
#include "lokscan.h"
#include "movshld.h"
#include "opcodes.h"
#include "operand.h"
#include "prntat.h"
#include "repops.h"
#include "rotface.h"
#include "rotscn.h"
#include "scnfor.h"
#include "shlddwn.h"
#include "simthen.h"
#include "tnkrec.h"
#include "trnface.h"
#include "turntnk.h"

/*
 * This file's own bss (c068 -G), in the image's order: 0x36eea..0x36f22.
 * The run's other users (every simulator module
 * through endbatl.c) read it through operand.h.
 */
struct tnkrec *curtnk;			/* 0x36eea -- the tank now running */
BYTE killist[NTANK + 1];	/* 0x36eee -- the dead, in order of death */
BYTE *simpc;				/* 0x36efe -- its program counter */
WORD simcur;				/* 0x36f02 -- its number */
WORD tkclock[NTANK];		/* 0x36f04 -- each tank's interpreter clock */

/*
 * The interpreter's tables, 0x32cf2..0x32fa6, in front of this file's one
 * literal.  Indexed by a tank's part choices (tr_part[0] the chassis,
 * tr_part[2] the CPU), a compass point, a terrain code or a weapon.
 */
BYTE mvcost[] = {			/* 0x32cf2 -- cycles the body costs a move */
	0, 5, 10, 0, 5, 5, 0, 10, 5, 5, 0
};
BYTE cpuadj[] = {			/* 0x32cfe -- what the CPU part takes off */
	0, 8, 4, 0, -3, -6, -7, -10, -13, -17, -20
};
BYTE clsred[] = {			/* 0x32d0a -- damage shift by chassis class */
	0, 0, 0, 2, 0, 2, 1, 2, 1, 1
};
BYTE amphib[] = {			/* 0x32d14 -- may this body cross water */
	0, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1
};
BYTE distreg[] = {			/* 0x32d20 */
	R_OBJDIST, R_ENEMYDIST, R_OBSTACLEDIST, R_ALLYDIST, R_ALLYENEMYDIST,
	R_COPYDIST, R_COPYENEMYDIST, R_ENEMYHQDIST, 0
};

WORD (*optab[NOPCODE])() = {		/* 0x32d2a -- the opcode handlers */
	opresum,	/* OP_END */
	movfwd,		/* OP_MOVEFWD */
	movback,	/* OP_MOVEBACK */
	firobj,		/* OP_FIREOBJ */
	selfdst,	/* OP_SELFDESTRUCT */
	turnlft,	/* OP_TURNLEFT */
	turnrgt,	/* OP_TURNRIGHT */
	turndir,	/* OP_TURNDIR */
	trntoxy,	/* OP_TURNXY */
	notscan,	/* OP_IFNOTSCANNED */
	detobs,		/* OP_DETECTDIR */
	trnehq,		/* OP_TURNEHQ */
	trnenm,		/* OP_TURNENEMY */
	scnehq,		/* OP_SCANEHQ */
	trdfunc,	/* OP_IFTREADSOK */
	ntrdfnc,	/* OP_IFTREADSBAD */
	hasfuel,	/* OP_IFFUEL */
	nofuel,		/* OP_IFNOFUEL */
	shldup,		/* OP_IFSHIELDUP */
	shlddwn,	/* OP_IFSHIELDDOWN */
	scnobj,		/* OP_SCANOBJ */
	rotlft,		/* OP_ROTLEFT */
	rotrgt,		/* OP_ROTRIGHT */
	rotdir,		/* OP_ROTDIR */
	lokscan,	/* OP_LOCK */
	unlscn,		/* OP_UNLOCK */
	scnlckd,	/* OP_IFLOCKED */
	scnunlk,	/* OP_IFUNLOCKED */
	scnfunc,	/* OP_IFSCANOK */
	nscnfnc,	/* OP_IFSCANBAD */
	firetnk,	/* OP_FIRETANK */
	wpnok,		/* OP_IFWEAPOK */
	nwpnok,		/* OP_IFWEAPBAD */
	jamscan,	/* OP_JAM */
	scanned,	/* OP_IFSCANNED */
	launscn,	/* OP_LAUNCH */
	dettnk,		/* OP_DETECTTANKDIR */
	detscn,		/* OP_DETECTSCANDIR */
	algntnk,	/* OP_ALIGNTANK */
	obstrct,	/* OP_IFOBSTRUCTED */
	notobst,	/* OP_IFNOTOBSTRUCTED */
	alignsc,	/* OP_IFALIGNED */
	nalign,		/* OP_IFNOTALIGNED */
	facenm,		/* OP_IFFACINGENEMY */
	nfacenm,	/* OP_IFNOTFACINGENEMY */
	remavl,		/* OP_IFREMOTE */
	remunav,	/* OP_IFNOREMOTE */
	facehq,		/* OP_IFFACINGEHQ */
	nfacehq,	/* OP_IFNOTFACINGEHQ */
	branch,		/* OP_BRANCH */
	opdo,		/* OP_DO */
	opret,		/* OP_RESUME */
	opasgn,		/* OP_SET */
	firexy,		/* OP_FIREXY */
	opadd,		/* OP_SETADD */
	opsub,		/* OP_SETSUB */
	rottoxy,	/* OP_ROTXY */
	rotenm,		/* OP_ROTENEMY */
	scnenm,		/* OP_SCANENEMY */
	enmfnd,		/* OP_IFENEMYFOUND */
	nenmfnd,	/* OP_IFNOENEMY */
	comoff,		/* OP_COMMOFF */
	comcpy,		/* OP_COPYDATA */
	objfnd,		/* OP_IFOBJFOUND */
	ifrel,		/* OP_IFREL */
	ehqfnd,		/* OP_IFEHQFOUND */
	ifadd,		/* OP_IFRELADD */
	ifsub,		/* OP_IFRELSUB */
	ehqnfnd,	/* OP_IFNOEHQ */
	facexy,		/* OP_IFFACINGXY */
	objnfnd,	/* OP_IFNOOBJ */
	enmnear,	/* OP_IFENEMYNEAR */
	enmbeyd,	/* OP_IFENEMYFAR */
	objnear,	/* OP_IFOBJNEAR */
	objbeyd,	/* OP_IFOBJFAR */
	haskit,		/* OP_IFKIT */
	nokit,		/* OP_IFNOKIT */
	raishld,	/* OP_RAISESHIELD */
	lowshld,	/* OP_LOWERSHIELD */
	nfacexy,	/* OP_IFNOTFACINGXY */
	algnscn,	/* OP_ALIGNSCAN */
	repintl,	/* OP_REPINTERNAL */
	reparmr,	/* OP_REPARMOR */
	reptred,	/* OP_REPTREADS */
	repscan,	/* OP_REPSCANNER */
	repweap,	/* OP_REPWEAPON */
	transmit,	/* OP_TRANSMIT */
	comon,		/* OP_COMMON */
	comclr,		/* OP_COMMCLEAR */
	getdist,	/* OP_GETDIST */
	firetdr,	/* OP_FIRETANKDIR */
	firscn,		/* OP_FIRESCANDIR */
	firobs,		/* OP_FIREOBSTR */
	keypres,	/* OP_IFKEY */
	keyeq,		/* OP_IFKEYEQ */
	objehq,		/* OP_IFOBJEHQ */
	objally,	/* OP_IFOBJALLYHQ */
	obsenhq,	/* OP_IFOBSTREHQ */
	obsally,	/* OP_IFOBSTRALLYHQ */
	firehq,		/* OP_FIREEHQ */
	ehqnear,	/* OP_IFEHQNEAR */
	ehqbeyd,	/* OP_IFEHQFAR */
	alyact,		/* OP_IFALLYACTIVE */
	alyinac,	/* OP_IFALLYINACTIVE */
	getrand,	/* OP_GETRANDOM */
	getrndt,	/* OP_GETRANDOMTO */
	opbeep,		/* OP_BEEP */
	opbreak		/* OP_BREAK */
};

WORD cpuspd[] = {			/* 0x32eda -- what each CPU part is worth */
	0, 159, 116, 95, 116, 159, 95, 116, 159, 116, 159
};
BYTE hitreg[] = {			/* 0x32ef0 -- the five registers a hit damages */
	R_INTDAMAGE, R_ARMORDAMAGE, R_TREADDAMAGE, R_WEAPDAMAGE, R_SCANDAMAGE
};
WORD simdcol[] = { 0, 1, 1, 1, 0, -1, -1, -1 };	/* 0x32ef6 -- column step per compass point */
WORD simdrow[] = { -1, -1, 0, 1, 1, 1, 0, -1 };	/* 0x32f06 -- row step per compass point */
BYTE shldsft[] = { 3, 3, 3, 2, 2, 1, 1, 1 };	/* 0x32f16 -- shield shift by weapon */
BYTE terrtyp[] = {			/* 0x32f1e -- terrain code to class */
	TT_ROAD, TT_GROUND, TT_GROUND, TT_GROUND,	/* 0 */
	TT_GROUND, TT_GROUND, TT_GROUND, TT_GROUND,	/* 4 */
	TT_GROUND, TT_GROUND, TT_ROAD, TT_GROUND,	/* 8 */
	TT_GROUND, TT_GROUND, TT_ROAD, TT_GROUND,	/* 12 */
	TT_GROUND, TT_ROAD, TT_GROUND, TT_GROUND,	/* 16 */
	TT_ROAD, TT_GROUND, TT_GROUND, TT_GROUND,	/* 20 */
	TT_GROUND, TT_GROUND, TT_GROUND, TT_GROUND,	/* 24 */
	TT_GROUND, TT_GROUND, TT_GROUND, TT_GROUND,	/* 28 */
	TT_GROUND, TT_GROUND, TT_GROUND, TT_GROUND,	/* 32 */
	TT_GROUND, TT_GROUND, TT_GROUND, TT_GROUND,	/* 36 */
	TT_GROUND, TT_GROUND, TT_GROUND, TT_GROUND,	/* 40 */
	TT_WATER, TT_WATER, TT_WATER, TT_WATER,		/* 44 */
	TT_WATER, TT_WATER, TT_WATER, TT_WATER,		/* 48 */
	TT_WATER, TT_ROAD, TT_TREES, TT_ROAD,		/* 52 */
	TT_ROAD, TT_GROUND, TT_GROUND, TT_GROUND,	/* 56 */
	TT_GROUND, TT_WALL, TT_WALL, TT_WALL,		/* 60 */
	TT_WALL, TT_HOUSE, TT_HOUSE, TT_HOUSE,		/* 64 */
	TT_HOUSE, TT_ROAD, TT_WATER, TT_WATER,		/* 68 */
	TT_HOUSE, TT_HOUSE, TT_HOUSE, TT_HOUSE,		/* 72 */
	TT_TREES, TT_GROUND, TT_ROAD, TT_ROAD,		/* 76 */
	TT_DEBRIS, TT_DEBRIS, TT_WALL, TT_HOUSE,	/* 80 */
	TT_DEBRIS, TT_WALL, TT_WALL, TT_WALL,		/* 84 */
	TT_TREES, TT_GROUND, TT_GROUND, TT_GROUND,	/* 88 */
	TT_WALL, TT_TREES, TT_WALL, TT_ROAD		/* 92 */
};
BYTE hitdmg[][8] = {			/* 0x32f7e -- damage by row and weapon */
	{ 10, 15, 18, 23, 28, 15, 40, 61 },
	{ 8, 10, 23, 28, 40, 56, 23, 61 },
	{ 4, 10, 15, 18, 35, 15, 45, 45 },
	{ 4, 10, 15, 10, 15, 15, 61, 45 },
	{ 4, 10, 15, 10, 15, 61, 61, 45 }
};

/*
 * One value operand: a literal, or a register when bit 7 is set.
 */
WORD opval()
{
	WORD	v;

	v = *simpc++;
	if (v & 0x80) {
		v &= 0x7f;
		if (v >= VAR_SYS)
			v = curtnk->tr_reg[v - VAR_SYS];
		else
			v = curtnk->tr_reg[R_USER + v];
	}
	return v;
}

/*
 * Store into variable reg, clamped to 0..100.
 */
VOID opset(reg, val)
WORD reg, val;
{
	if (val < 0)
		val = 0;
	else if (val > 100)
		val = 100;
	curtnk->tr_reg[R_USER + (reg & 31)] = val;
}

/*
 * One label operand, high byte first, checked against the program's end.
 */
WORD oplab()
{
	WORD	lab;

	lab = (*simpc++ & 255) << 8;
	lab += *simpc++ & 255;
	if ((lab & 0x3fff) >= (WORD)((BYTE *)(&tnkptr[1])[simcur] - curtnk->tr_mem))
		Error("Lab 0x%x/0x%x tnk %d off 0x%x", lab,
			(WORD)((BYTE *)(&tnkptr[1])[simcur] - curtnk->tr_mem), simcur + 1,
			(WORD)(simpc - curtnk->tr_mem));
	return lab;
}

/*
 * a <rel> b, for the six relational operator codes of the editor's ?b3.
 */
WORD oprel(a, rel, b)
WORD a, rel, b;
{
	a &= 255;
	b &= 255;
	switch (rel) {
	case 0:
		return a == b;
	case 1:
		return a != b;
	case 2:
		return a < b;
	case 3:
		return a > b;
	case 4:
		return a >= b;
	case 5:
		return a <= b;
	}
	return 0;
}
