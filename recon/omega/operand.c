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
 * checked against the size of the tank's program -- tnkend[simcur] less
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
 *   tnkend is ldtnk.c's struct tnkrec *[], so the end is cast (BYTE *).
 *
 * FLAGS.  c068 -s -Z; c168 -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O
 * -R -I -@memarra -@idxreg -@relnr -U -@asgadd -@relltoi (the region's base
 * minus -q); as68 -j -k -q -r -m -g -c; optimize -r -x -a.
 *   c068 -Z   oprel's switch opens cmp #0,d0, not tst.
 *   as68 -c   oprel's case bodies keep word branches across the case labels.
 *   -q OFF    opset evaluates `66 + (reg & 31)' left first (move #66,d1
 *             before move 8(a6),d2); -q reverses them.
 *   -@memarra tr_reg[k] through curtnk: lea 70(a0),a0 / 0(a0,d0.w).
 *   -@idxreg  tnkend[simcur]: move.l 0(a0,d1.w),d1 rather than ext.l/add.l.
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

EXTERN VOID Error();			/* 0x15be4 -- report and carry on */

/* the opcode handlers optab names, in address order */
EXTERN VOID algntnk();			/* 0x19682 -- fireops.c */
EXTERN VOID algnscn();			/* 0x196a4 -- fireops.c */
EXTERN VOID opbeep();			/* 0x196c6 -- fireops.c */
EXTERN VOID opbreak();			/* 0x196e6 -- fireops.c */
EXTERN VOID comclr();			/* 0x1972c -- fireops.c */
EXTERN VOID comcpy();			/* 0x1976c -- fireops.c */
EXTERN VOID detobs();			/* 0x197fa -- fireops.c */
EXTERN VOID detscn();			/* 0x19812 -- fireops.c */
EXTERN VOID dettnk();			/* 0x1982a -- fireops.c */
EXTERN VOID firehq();			/* 0x19842 -- fireops.c */
EXTERN VOID firobj();			/* 0x19876 -- fireops.c */
EXTERN VOID firobs();			/* 0x198aa -- fireops.c */
EXTERN VOID firscn();			/* 0x198de -- fireops.c */
EXTERN VOID firetnk();			/* 0x19952 -- fireops.c */
EXTERN VOID firetdr();			/* 0x19986 -- fireops.c */
EXTERN VOID firexy();			/* 0x199fa -- fireops.c */
EXTERN VOID getdist();			/* 0x19a20 -- fireops.c */
EXTERN VOID getrand();			/* 0x19a96 -- fireops.c */
EXTERN VOID getrndt();			/* 0x19aba -- fireops.c */
EXTERN VOID opdo();			/* 0x19b70 -- branch.c */
EXTERN VOID branch();			/* 0x19b88 -- branch.c */
EXTERN VOID alignsc();			/* 0x19cac -- simthen.c */
EXTERN VOID alyact();			/* 0x19ce0 -- simthen.c */
EXTERN VOID alyinac();			/* 0x19d90 -- simthen.c */
EXTERN VOID ehqfnd();			/* 0x19e40 -- simthen.c */
EXTERN VOID ehqnear();			/* 0x19e62 -- simthen.c */
EXTERN VOID ehqnfnd();			/* 0x19ea2 -- simthen.c */
EXTERN VOID ehqbeyd();			/* 0x19ec8 -- simthen.c */
EXTERN VOID facehq();			/* 0x19f0a -- simthen.c */
EXTERN VOID facenm();			/* 0x19f3e -- simthen.c */
EXTERN VOID facexy();			/* 0x19f72 -- simthen.c */
EXTERN VOID hasfuel();			/* 0x19f98 -- simthen.c */
EXTERN VOID haskit();			/* 0x19fb4 -- simthen.c */
EXTERN VOID nalign();			/* 0x19fd6 -- simthen.c */
EXTERN VOID nfacehq();			/* 0x1a00a -- simthen.c */
EXTERN VOID nfacenm();			/* 0x1a03e -- simthen.c */
EXTERN VOID nfacexy();			/* 0x1a072 -- simthen.c */
EXTERN VOID nofuel();			/* 0x1a098 -- simthen.c */
EXTERN VOID nokit();			/* 0x1a0b4 -- simthen.c */
EXTERN VOID notobst();			/* 0x1a0da -- simthen.c */
EXTERN VOID remunav();			/* 0x1a106 -- simthen.c */
EXTERN VOID notscan();			/* 0x1a12c -- simthen.c */
EXTERN VOID nscnfnc();			/* 0x1a1a6 -- ifnot.c */
EXTERN VOID nenmfnd();			/* 0x1a1e8 -- ifnot.c */
EXTERN VOID ntrdfnc();			/* 0x1a20e -- ifnot.c */
EXTERN VOID nwpnok();			/* 0x1a23a -- ifnot.c */
EXTERN VOID objehq();			/* 0x1a268 -- ifobj.c */
EXTERN VOID objfnd();			/* 0x1a302 -- ifobj.c */
EXTERN VOID objally();			/* 0x1a324 -- ifobj.c */
EXTERN VOID objnear();			/* 0x1a3ba -- ifobj.c */
EXTERN VOID objnfnd();			/* 0x1a3fa -- ifobj.c */
EXTERN VOID objbeyd();			/* 0x1a420 -- ifobj.c */
EXTERN VOID obsenhq();			/* 0x1a462 -- ifobj.c */
EXTERN VOID obsally();			/* 0x1a4fc -- ifobj.c */
EXTERN VOID obstrct();			/* 0x1a592 -- ifobstr.c */
EXTERN VOID remavl();			/* 0x1a5be -- ifobstr.c */
EXTERN VOID scnlckd();			/* 0x1a5e0 -- ifobstr.c */
EXTERN VOID scanned();			/* 0x1a634 -- ifscan.c */
EXTERN VOID scnfunc();			/* 0x1a6a8 -- ifscan.c */
EXTERN VOID scnunlk();			/* 0x1a6e8 -- ifscan.c */
EXTERN VOID shlddwn();			/* 0x1a740 -- shlddwn.c */
EXTERN VOID shldup();			/* 0x1a766 -- shlddwn.c */
EXTERN VOID enmfnd();			/* 0x1a788 -- shlddwn.c */
EXTERN VOID enmnear();			/* 0x1a7aa -- shlddwn.c */
EXTERN VOID enmbeyd();			/* 0x1a7ea -- ifrange.c */
EXTERN VOID trdfunc();			/* 0x1a82c -- ifrange.c */
EXTERN VOID ifrel();			/* 0x1a858 -- ifrange.c */
EXTERN VOID ifadd();			/* 0x1a8a2 -- ifops.c */
EXTERN VOID ifsub();			/* 0x1a8fa -- ifops.c */
EXTERN VOID wpnok();			/* 0x1a956 -- ifops.c */
EXTERN VOID jamscan();			/* 0x1a982 -- jamscan.c */
EXTERN VOID launscn();			/* 0x1aa02 -- launscn.c */
EXTERN VOID opasgn();			/* 0x1ac64 -- asgops.c */
EXTERN VOID opadd();			/* 0x1ac94 -- asgops.c */
EXTERN VOID opsub();			/* 0x1acd2 -- asgops.c */
EXTERN VOID lokscan();			/* 0x1ad14 -- lokscan.c */
EXTERN VOID lowshld();			/* 0x1ae46 -- movshld.c */
EXTERN VOID movback();			/* 0x1af3e -- movshld.c */
EXTERN VOID movfwd();			/* 0x1af6e -- movshld.c */
EXTERN VOID raishld();			/* 0x1af98 -- movshld.c */
EXTERN VOID keypres();			/* 0x1afe2 -- ifkey.c */
EXTERN VOID keyeq();			/* 0x1affc -- ifkey.c */
EXTERN VOID reparmr();			/* 0x1b118 -- repops.c */
EXTERN VOID repintl();			/* 0x1b12c -- repops.c */
EXTERN VOID repscan();			/* 0x1b140 -- repops.c */
EXTERN VOID reptred();			/* 0x1b154 -- repops.c */
EXTERN VOID repweap();			/* 0x1b168 -- repops.c */
EXTERN VOID opret();			/* 0x1b17c -- repops.c */
EXTERN VOID opresum();			/* 0x1b1ba -- rotscn.c */
EXTERN VOID rotlft();			/* 0x1b1e6 -- rotscn.c */
EXTERN VOID rotrgt();			/* 0x1b212 -- rotscn.c */
EXTERN VOID rotdir();			/* 0x1b23e -- rotscn.c */
EXTERN VOID rotenm();			/* 0x1b29c -- rotface.c */
EXTERN VOID rottoxy();			/* 0x1b2d0 -- rotface.c */
EXTERN VOID scnehq();			/* 0x1b2f6 -- scnfor.c */
EXTERN VOID scnobj();			/* 0x1b30e -- scnfor.c */
EXTERN VOID scnenm();			/* 0x1b326 -- scnfor.c */
EXTERN VOID selfdst();			/* 0x1b33e -- scnfor.c */
EXTERN VOID comoff();			/* 0x1b366 -- comlink.c */
EXTERN VOID comon();			/* 0x1b38c -- comlink.c */
EXTERN VOID transmit();		/* 0x1b3b4 -- comlink.c */
EXTERN VOID turnlft();			/* 0x1b698 -- turntnk.c */
EXTERN VOID turnrgt();			/* 0x1b6c4 -- turntnk.c */
EXTERN VOID turndir();			/* 0x1b6f0 -- turntnk.c */
EXTERN VOID trnehq();			/* 0x1b74e -- trnface.c */
EXTERN VOID trnenm();			/* 0x1b782 -- trnface.c */
EXTERN VOID trntoxy();			/* 0x1b7b6 -- trnface.c */
EXTERN VOID unlscn();			/* 0x1b7dc -- trnface.c */

/*
 * The cybertank record, 170 bytes -- movtank.c's, unchanged.
 */
struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_wait;		/* 68 -- cycles still owed for this opcode */
	BYTE	tr_depth;		/* 69 -- GOSUB nesting */
	BYTE	tr_reg[98];		/* 70 -- INVGet's register file */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

EXTERN struct tnkrec *tnkend[];		/* 0x39234 -- and the byte past it */

/*
 * This file's own bss (c068 -G), in the image's order: 0x36eea..0x36f22.
 * The run's other users (every simulator module
 * through endbatl.c) keep EXTERN declarations.
 */
struct tnkrec *curtnk;			/* 0x36eea -- the tank now running */
BYTE killist[16];			/* 0x36eee -- the dead in the order they died */
BYTE *simpc;				/* 0x36efe -- its program counter */
WORD simcur;				/* 0x36f02 -- its number */
WORD tkclock[15];			/* 0x36f04 -- each tank's interpreter clock */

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
BYTE distreg[] = { 7, 11, 15, 31, 35, 50, 54, 44, 0 };	/* 0x32d20 */

WORD (*optab[])() = {			/* 0x32d2a -- the 108 opcode handlers */
	opresum, movfwd, movback, firobj, selfdst,
	turnlft, turnrgt, turndir, trntoxy, notscan,
	detobs, trnehq, trnenm, scnehq, trdfunc,
	ntrdfnc, hasfuel, nofuel, shldup, shlddwn,
	scnobj, rotlft, rotrgt, rotdir, lokscan,
	unlscn, scnlckd, scnunlk, scnfunc, nscnfnc,
	firetnk, wpnok, nwpnok, jamscan, scanned,
	launscn, dettnk, detscn, algntnk, obstrct,
	notobst, alignsc, nalign, facenm, nfacenm,
	remavl, remunav, facehq, nfacehq, branch,
	opdo, opret, opasgn, firexy, opadd,
	opsub, rottoxy, rotenm, scnenm, enmfnd,
	nenmfnd, comoff, comcpy, objfnd, ifrel,
	ehqfnd, ifadd, ifsub, ehqnfnd, facexy,
	objnfnd, enmnear, enmbeyd, objnear, objbeyd,
	haskit, nokit, raishld, lowshld, nfacexy,
	algnscn, repintl, reparmr, reptred, repscan,
	repweap, transmit, comon, comclr, getdist,
	firetdr, firscn, firobs, keypres, keyeq,
	objehq, objally, obsenhq, obsally, firehq,
	ehqnear, ehqbeyd, alyact, alyinac, getrand,
	getrndt, opbeep, opbreak
};

WORD cpuspd[] = {			/* 0x32eda -- what each CPU part is worth */
	0, 159, 116, 95, 116, 159, 95, 116, 159, 116, 159
};
BYTE hitreg[] = { 17, 25, 24, 28, 4 };	/* 0x32ef0 -- the five registers a hit damages */
WORD simdcol[] = { 0, 1, 1, 1, 0, -1, -1, -1 };	/* 0x32ef6 -- column step per compass point */
WORD simdrow[] = { -1, -1, 0, 1, 1, 1, 0, -1 };	/* 0x32f06 -- row step per compass point */
BYTE shldsft[] = { 3, 3, 3, 2, 2, 1, 1, 1 };	/* 0x32f16 -- shield shift by weapon */
BYTE terrtyp[] = {			/* 0x32f1e -- terrain code to class */
	0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1,
	1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 0, 4, 0, 0, 1, 1, 1, 1, 6, 6, 6,
	6, 5, 5, 5, 5, 0, 2, 2, 5, 5, 5, 5, 4, 1, 0, 0,
	3, 3, 6, 5, 3, 6, 6, 6, 4, 1, 1, 1, 6, 4, 6, 0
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
		if (v >= 48)
			v = curtnk->tr_reg[v - 48];
		else
			v = curtnk->tr_reg[66 + v];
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
	curtnk->tr_reg[66 + (reg & 31)] = val;
}

/*
 * One label operand, high byte first, checked against the program's end.
 */
WORD oplab()
{
	WORD	lab;

	lab = (*simpc++ & 255) << 8;
	lab += *simpc++ & 255;
	if ((lab & 0x3fff) >= (WORD)((BYTE *)tnkend[simcur] - curtnk->tr_mem))
		Error("Lab 0x%x/0x%x tnk %d off 0x%x", lab,
			(WORD)((BYTE *)tnkend[simcur] - curtnk->tr_mem), simcur + 1,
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
