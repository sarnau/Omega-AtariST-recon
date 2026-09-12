/*
 * BRANCH.C - the two control-flow opcodes and the segment-call helper they
 * share, at 0x19ae2..0x19bcc.
 *
 * Three link a6 frames and no tail gap, 234 bytes, between the rts at
 * 0x19ae0 that closes GET RANDOM TO and the link at 0x19bcc that opens
 * committed simthen.c.  The object emits no .data and no .bss.
 *
 *   slot  address   statement                     name
 *     --  0x19ae2   (no statement -- the helper)  opcall
 *     50  0x19b70   DO <label>                    opdo
 *     49  0x19b88   BRANCH TO <label>             branch
 *
 * WHY THIS IS ITS OWN FILE.  Every statement from 0x19682 to 0x19aba runs
 * in alphabetical order by first word -- ALIGN, BEEP, BREAK, CLEAR, COPY,
 * DETECT, FIRE, GET DISTANCE, GET RANDOM, GET RANDOM TO -- and DO and
 * BRANCH TO break it, where the alphabet would put them before BREAK.  The
 * helper they share has no statement to sort by and sits ahead of them,
 * reached only from them: a file opening with its own private routine.
 * That is the signature that identified committed ifkey.c, whose IF LAST
 * KEY pair sits between RAISE and REPAIR.  It is not proof -- the whole run
 * 0x1972c through 0x1a1a6 concatenates byte-identically under a union flag
 * set -- but the order is the only evidence that distinguishes them and it
 * points here.
 *
 * WHAT THEY DO.  opcall pushes simpc on curtnk->tr_seg[], shifting the
 * eight-deep stack down when it is full, and sets simpc = tr_mem + (label &
 * 0x7fff).  It is the exact mirror of committed repops.c's RESUME, which
 * pops the same stack.  branch calls it when bit 15 of the label is set --
 * a GOSUB rather than a jump -- and otherwise stores the target outright.
 * That high bit is the convention committed simthen.c describes from the
 * other side: simthen takes a THEN branch by calling branch, so THEN and
 * BRANCH TO share it.
 *
 * THE SHIFT MOVES 32 BYTES WHERE 28 WOULD DO -- the original's own
 * off-by-one, harmless only because the next statement overwrites
 * tr_seg[7] anyway.
 *
 * branch is referenced from its optab slot at 0x32dee, from simthen
 * (0x19bd8) and from both ALLY TANK handlers (0x19d6e, 0x19e1e), so it is
 * an exported global and its spelling is fixed for those three callers.
 * oplab 0x1844a, the label-operand fetch beside opval, is named from the
 * binary's own string "Lab 0x%x/0x%x tnk %d off 0x%x" at 0x32fa6 and is
 * called only from these two opcodes; its own file is not reconstructed
 * yet, so treat that spelling as provisional.
 *
 * BYTE-IDENTICAL: 234 bytes, and identical in all 234 once every external
 * is resolved from the object's own symbol table and relocation stream and
 * patched in.  The module's masked skeleton occurs exactly once in the
 * 0x30b90 text; opdo's 24-byte forwarder taken alone matches three
 * addresses and would need a pin, the module does not.
 *
 * FLAGS: the base plus -P, -@leaidx, -@memarra, -@idxstore, -@globptr and
 * the new -@adrmem.  Two source shapes carry bytes here: `&curtnk->tr_seg[1L]'
 * needs the L, because under -P an int constant scaled by 4 routes through
 * d3; and the store is written base-first, `simpc = &curtnk->tr_mem[ofs &
 * 0x7fff]'.
 *
 * NEW FLAG -@adrmem.  ct_bopaddr is gated on ISARRBASE, which -@memarr and
 * -@memarra widen to a member array reached through a pointer.  This file
 * needs -@memarra for its four lea k(An),An AND needs ct_bopaddr not to
 * fire on curtnk->tr_mem, and nothing existing separates the two -- all 63
 * named flags and every letter flag were tried, and only -@leaadd moved the
 * count, the wrong way.  -@adrmem narrows that one gate to ISBASEADDR.
 * Measured: every object the build produces is byte-for-byte identical to
 * the stock compiler's.
 */
#include "portab.h"
EXTERN WORD rand();			/* 0x15972 -- 0..n-1, fldrnd.c */
EXTERN WORD oplab();			/* 0x1844a -- one p-code label operand */
EXTERN VOID memmove_src2dest();		/* 0x30894 -- mem.c */
EXTERN BYTE *simpc;			/* 0x36efe -- its program counter */
EXTERN VOID doscan();			/* 0x18e22 -- sweep for a thing, answer in four registers */
EXTERN VOID dofire();			/* 0x19484 -- put a round on a square (row, column) */
EXTERN WORD simdcol[];			/* 0x32ef6 -- column step per compass point */
EXTERN WORD simdrow[];			/* 0x32f06 -- row step per compass point */
EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN WORD abs();			/* 0x3080a */
EXTERN WORD max();			/* 0x30824 */
EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank now running */
EXTERN WORD simdcol[];			/* 0x32ef6 -- column step per compass point */
EXTERN WORD simdrow[];			/* 0x32f06 -- row step per compass point */

/*
 * The cybertank record, 170 bytes -- rdbatl.c's, with simexec.c's split of
 * the two bytes at 68 into the cycle counter and the call depth.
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

/*
 * Push simpc and jump -- the other half of repops.c's opret.
 */
VOID opcall(ofs)
WORD ofs;
{
	if (curtnk->tr_depth >= 8)
		memmove_src2dest(&curtnk->tr_seg[1L], curtnk->tr_seg, 32);
	else
		curtnk->tr_depth++;
	curtnk->tr_seg[curtnk->tr_depth - 1] = simpc;
	simpc = &curtnk->tr_mem[ofs & 0x7fff];
}

/*
 * DO <label> -- opcode 50.
 */
VOID opdo()
{
	opcall(oplab());
}

/*
 * BRANCH TO <label> -- opcode 49.  Bit 15 of the label says the target is
 * a subroutine, so this is where a DO written as a branch comes back.
 */
VOID branch()
{
	WORD	ofs;

	ofs = oplab();
	if (ofs & 0x8000)
		opcall(ofs);
	else
		simpc = &curtnk->tr_mem[ofs];
}
