/*
 * TURNTNK.C - the cybertank language's four TURN TANK opcodes, at 0x1b698.
 *
 * Four link a6 frames and no tail gap: 0x1b698 (44), 0x1b6c4 (44), 0x1b6f0
 * (24) and 0x1b708 (70), 182 bytes, between the rts at 0x1b696 and the link
 * at 0x1b74e.  No .data at all, so this module owns none of the literal run
 * and the adjacency argument does not arise.
 *
 * WHAT THEY ARE.  The battle loop's interpreter dispatches through the
 * 108-entry table at 0x32d2a -- `(*optab[op])()' at 0x1c60e, bounded by the
 * cmp.w #108 at 0x1c5c2 -- and three of these four are entries in it:
 *
 *      table slot   address    what the editor calls it
 *          5        0x1b698    TURN * TANK LEFT  <n>
 *          6        0x1b6c4    TURN * TANK RIGHT <n>
 *          7        0x1b6f0    TURN * TANK TO    <direction>
 *
 * Those names are not coined.  BUTTONS.DAT, the button panel's statement
 * table, spells each statement as a run of indices into cmdtab (the 172-entry
 * command table at 0x35a3c that pcmdsrc.c binary-searches) followed by 0xFC
 * and the opcode number, exactly the encoding butgetwd.c documents for the
 * syntax runs.  The three runs are 9D AB 91 64 FC 05, 9D AB 91 84 FC 06 and
 * 9D AB 91 99 FC 07 -- cmdtab[157] TURN, cmdtab[171] the empty separator,
 * cmdtab[145] TANK, then LEFT / RIGHT / TO, then opcode 5, 6 and 7.  The
 * fourth function is not in the table; it is the shared tail of the three
 * statements that name a square instead of a heading (slots 8, 11 and 12,
 * "TURN * TANK TO <xy>" and "TURN * TANK TO FACE ...").
 *
 * The run at 0x1b1e6..0x1b29c is this module's twin, instruction for
 * instruction, for ROTATE SCANNER: 0x1b1e6 / 0x1b212 / 0x1b23e are table
 * slots 21 / 22 / 23 and BUTTONS.DAT spells them 85 8A 64 / 85 8A 84 /
 * 85 8A 99 -- ROTATE SCANNER LEFT / RIGHT / TO -- and 0x1b256 is its
 * turnxy().  The two differ in exactly two places: which register holds the
 * facing (19 here, 1 there) and which mover is called (0x18da0 here,
 * 0x18d26 there).  0x18da0 ends in tnkturn() (0x20ff0), which committed
 * tnkturn.c names and which INVSets register 19, the hull heading; 0x18d26
 * ends in tnkrot() (0x20f16), which INVSets 62.  So this file is the chassis
 * half and that one is the scanner half, and neither is the other's helper:
 * each of the eight functions is reached only from the opcode table or from
 * its own half's callers.
 *
 * COINED HERE, with the evidence:
 *   turnlft 0x1b698, turnrgt 0x1b6c4, turndir 0x1b6f0 -- after the
 *          statements BUTTONS.DAT gives them, not after the file.  Alcyon
 *          keeps seven source characters, and the three differ inside that.
 *   turnxy  0x1b708 -- "turn the chassis toward a square".  Its three
 *          callers are 0x1b74e, 0x1b782 and 0x1b7b6, all of them below it
 *          and all of them outside this module's 182 bytes; each pushes a
 *          row/column pair (registers 43/42, registers 10/9, and two fetched
 *          operands respectively) and nothing else.
 *   opval   0x18392 -- the interpreter's operand fetch: it takes the byte at
 *          curtnk->tr_pc++, and when bit 7 is set reads a register instead,
 *          tr_reg[v - 48] for v >= 48 and tr_reg[66 + v] below.  38 call
 *          sites, four of them here.
 *   opturn  0x18da0 -- the shared body of the TURN TANK opcodes: it sets
 *          tr_wait, refuses the move when tread damage has reached 100 or
 *          the chassis part is missing, masks the heading with 7, and hands
 *          it to tnkturn(0x36f02, dir, TRUE) before writing register 19.
 *          Five call sites: 0x1969a and the four here.  Its scanner twin at
 *          0x18d26 wants the matching name when that half is reconstructed.
 * NOT coined: dirto (0x158ca) and curtnk (0x36eea) are read out of committed
 * flddir.c and batlset.c, and struct tnkrec below is batlset.c's, verbatim.
 * dirto(y, x, ty, tx) answers 1..8 clockwise from north-east with 8 for due
 * north; flddir.c is where that reading comes from, and it is the reason
 * registers 23 and 22 go in in that order here.  Ghidra has no name for any
 * of the four.
 *
 * SHAPES THAT CARRY BYTES.  `curtnk->tr_reg[19] - opval()' and not
 * `opval()' first: the original calls, moves the result aside and then loads
 * the register, which is the right-operand-is-a-call register form.  Writing
 * the subtraction the other way round cannot produce sub.w d1,d0 at all, and
 * for the add the two are distinguishable only by which register the sum
 * lands in.  turnxy's two parameters are pushed straight through with no
 * widening, so they are WORD, and the three registers are loaded move.b /
 * ext.w, so tr_reg is a signed BYTE array -- both of which batlset.c
 * already has.
 *
 * FLAGS: the round's base set plus -@leaidx and -@globidx.  -@leaidx is what
 * puts the lea of the 70-byte member offset in front of the constant
 * subscript instead of working the sum out in a data register.  -@globidx is
 * new this round and is described in cgen.h: the two register-form binop
 * rows whose right operand is a call (ct_bopcall under -X and ct_bopregw
 * under -@bopvh) bound their left operand at SU_ADDR, because the body
 * leaves the left in CR with nothing telling the allocator NR is taken, and
 * curtnk->tr_reg[19] is one ADD deeper than an addressable operand and so
 * scores SU_EASY.  Without it the two arithmetic opcodes fall to ctbop09 and
 * subtract the call's result off the stack -- sub.w (sp)+,d0, an instruction
 * that appears nowhere in OMEGA.PRG.  The flag is gated on the left operand
 * being exactly a constant element of an array member reached through a
 * global pointer, which renders through a scratch address register and never
 * touches NR.  All 265 objects in recon/build rebuild byte-identically with
 * it compiled in and off, and also with it forced on for every module.
 */
#include "portab.h"

EXTERN WORD dirto();			/* 0x158ca -- the eight-way heading test */
EXTERN WORD opval();			/* 0x18392 -- fetch one operand */
EXTERN VOID opturn();			/* 0x18da0 -- swing the chassis to a heading */

/*
 * The cybertank record, batlset.c's, unchanged.  Only tr_reg is touched
 * here: 19 is the hull heading, 22 the column and 23 the row.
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

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank being run */

/*
 * TURN * TANK LEFT <n> -- opcode 5.
 */
VOID turnlft()
{
	opturn(curtnk->tr_reg[19] - opval());
}

/*
 * TURN * TANK RIGHT <n> -- opcode 6.
 */
VOID turnrgt()
{
	opturn(curtnk->tr_reg[19] + opval());
}

/*
 * TURN * TANK TO <direction> -- opcode 7.
 */
VOID turndir()
{
	opturn(opval());
}

/*
 * Swing the chassis round to face a square.  Opcodes 8, 11 and 12 are the
 * three statements that reach it, and all three are below this module.
 */
VOID turnxy(row, col)
WORD row;
WORD col;
{
	opturn(dirto(curtnk->tr_reg[23], curtnk->tr_reg[22], row, col));
}
