/*
 * ROTFACE.C - the scanner half of the "turn to face a square" opcodes,
 * at 0x1b256..0x1b2f6.
 *
 * Three link a6 frames and no tail gap: rotxy 0x1b256 (70), rotenm
 * 0x1b29c (52) and rottoxy 0x1b2d0 (38), 160 bytes.  No .data at all, so
 * this module owns none of the literal run and the adjacency argument
 * does not arise here.
 *
 * WHAT THEY ARE.  Two of the three are entries in optab[], the 108-entry
 * table at 0x32d2a that simexec.c dispatches through, so nothing in the
 * text calls them by address:
 *
 *     56   ROTATE <the> SCANNER TO <n> <n>                rottoxy
 *     57   ROTATE <the> SCANNER TO FACE <the> ENEMY TANK  rotenm
 *
 * Those readings are NEW_SYN.DAT's own, rendered through cmdtab
 * (0x35a3c) the way butgetwd.c documents the syntax runs; tools/opcodes.py
 * prints them.  rotxy is not in the table: it is the shared tail of the
 * two, and its only two references in the whole text are the jsr operands
 * at 0x1b2c6 and 0x1b2ec, both inside this module.  It is therefore this
 * file's private helper and is defined before its callers, so no forward
 * declaration is needed.
 *
 * This module is committed turntnk.c/trnface.c's twin, instruction for
 * instruction.  turntnk.c already records the correspondence: the chassis
 * helper turnxy 0x1b708 and the scanner helper rotxy 0x1b256 differ only
 * in which mover they call -- 0x18da0 (opturn, which ends in tnkturn()
 * 0x20ff0 and INVSets register 19, the hull heading) against 0x18d26,
 * which ends in tnkrot() 0x20f16 and INVSets register 62, the SCANNER
 * facing.  Everything else is identical, down to the two registers read:
 * both helpers take dirto() (0x158ca) from the tank's own row 23 and
 * column 22 to the square they are handed, because it is the tank's
 * position that both the chassis and the scanner rotate about.
 *
 * rotenm is trnenm's twin (committed trnface.c, 0x1b782) and reads the
 * ENEMY triple, registers 9/10/11, as row 10 and column 9 -- committed
 * tnkdist.c is where that split comes from, and comlink.c reads the same
 * pair when it relays a sighting.  rottoxy is trntoxy's twin (0x1b7b6):
 * two operands off the p-code stream with opval() (0x18392), x first,
 * parked in the whole of the link a6,#-2 frame because rotxy wants the
 * row first.  Writing rotxy(opval(), opval()) would push right to left
 * with no local at all and lose the store-and-reload at 0x1b2da.
 *
 * COINED HERE, with the evidence:
 *   rottoxy 0x1b2d0, rotenm 0x1b29c -- after the statements NEW_SYN.DAT
 *          gives them, not after the file, and deliberately parallel to
 *          committed trnface.c's trntoxy and trnenm for the identical
 *          chassis statements.  Alcyon keeps seven source characters and
 *          the two differ inside that.
 *   rotxy   0x1b256 -- "rotate the scanner toward a square", the scanner
 *          spelling of committed trnface.c's turnxy.
 *   oprot   0x18d26 -- the shared body of the ROTATE SCANNER opcodes and
 *          the exact twin of turntnk.c's opturn 0x18da0, which is the
 *          name turntnk.c asks for ("its scanner twin at 0x18d26 wants
 *          the matching name when that half is reconstructed").  It is
 *          NOT tnkrot: committed tnkrot.c has already taken that for
 *          0x20f16, the INVSet-62 primitive oprot ends in.
 * NOT coined: dirto (0x158ca), opval (0x18392) and curtnk (0x36eea) are
 * read out of committed flddir.c, comlink.c and batlset.c, and struct
 * tnkrec below is rdbatl.c's/trnface.c's, verbatim.  Ghidra has no name
 * for any of the three functions.
 *
 * SHAPES THAT CARRY BYTES.  rotxy's two parameters are pushed straight
 * through with no widening, so they are WORD; the four register reads are
 * move.b / ext.w, so tr_reg is a signed BYTE array -- both of which
 * batlset.c already has.  The argument order (row, column) is fixed by
 * dirto(y, x, ty, tx), flddir.c's, which is why 23 goes in before 22.
 *
 * Flags: the baseline plus -@leaidx, which puts the lea of the 70-byte
 * member offset in front of the constant subscript instead of working the
 * sum out in a data register -- exactly trnface.c's need.  trnface.c also
 * wants -@memarra, the store half of curtnk->tr_reg[k]; this module never
 * stores to a register, so that one is inert here and is left off.
 */
#include "portab.h"

EXTERN WORD dirto();			/* 0x158ca -- the eight-way heading test */
EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN VOID oprot();			/* 0x18d26 -- swing the scanner to a heading */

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

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank now running */

/*
 * Swing the scanner round to face a square.  Private to this file: the
 * two opcodes below are its only callers.
 */
VOID rotxy(row, col)
WORD row;
WORD col;
{
	oprot(dirto(curtnk->tr_reg[23], curtnk->tr_reg[22], row, col));
}

/*
 * ROTATE <the> SCANNER TO FACE <the> ENEMY TANK -- opcode 57.
 */
VOID rotenm()
{
	rotxy(curtnk->tr_reg[10], curtnk->tr_reg[9]);
}

/*
 * ROTATE <the> SCANNER TO <n> <n> -- opcode 56.
 */
VOID rottoxy()
{
	WORD	x;

	x = opval();
	rotxy(opval(), x);
}
