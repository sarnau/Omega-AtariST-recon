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
