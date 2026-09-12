/*
 * ROTSCN.C - the RESUME opcode and the three ROTATE SCANNER opcodes,
 * at 0x1b1ba..0x1b256.
 *
 * Four link a6 frames and no tail gap: 0x1b1ba (44), 0x1b1e6 (44),
 * 0x1b212 (44) and 0x1b23e (24), 156 bytes, between the rts at 0x1b1b8 and
 * the link at 0x1b256.  No .data and no .bss, so this module owns none of
 * any literal run and the adjacency argument does not arise.
 *
 * WHAT THEY ARE.  All four are entries in optab[], the 108-entry opcode
 * table at 0x32d2a that simexec.c dispatches through with (*optab[op])(),
 * so nothing in the text calls them by address and the caller scan finds
 * nothing.  Their slots are 0x32d2a (0), 0x32d7e (21), 0x32d82 (22) and
 * 0x32d86 (23).  NEW_SYN.DAT -- 109 big-endian offsets followed by one run
 * of cmdtab indices per opcode, in opcode order, the encoding butgetwd.c
 * documents -- renders those four runs against cmdtab (0x35a3c) as
 *
 *      slot 0    82                RESUME
 *      slot 21   85 AB 8A 64 AC    ROTATE <the> SCANNER LEFT  <n>
 *      slot 22   85 AB 8A 84 AC    ROTATE <the> SCANNER RIGHT <n>
 *      slot 23   85 AB 8A 99 AC    ROTATE <the> SCANNER TO    <direction>
 *
 * cmdtab[130] RESUME, cmdtab[133] ROTATE, cmdtab[171] the empty separator,
 * cmdtab[138] SCANNER, then LEFT / RIGHT / TO and the operand marker.  The
 * last three are exactly the runs turntnk.c quotes for this half.
 *
 * THE SCANNER TWIN.  turntnk.c (0x1b698) says of this run that it is its
 * own module instruction for instruction, and it is: rotlft/rotrgt/rotdir
 * differ from turnlft/turnrgt/turndir in exactly two things, the register
 * that holds the facing -- 1 here, the scanner heading scnlock.c writes
 * with calcdir(), against 19 there, the hull heading -- and the mover,
 * 0x18d26 here against 0x18da0 there.  0x18d26 ends in tnkrot() (0x20f16),
 * which INVSets register 1; 0x18da0 ends in tnkturn() (0x20ff0), which
 * INVSets 19.  So this is the scanner half and that one the chassis half,
 * and the C source of the three is character for character turntnk.c's with
 * the subscript and the callee changed.
 *
 * RESUME, opcode 0, is not a scanner opcode; it is here because this whole
 * stretch of text is one run of optab bodies in the editor's own statement
 * order (0x1b118 REPAIR ARMOR, 0x1b12c REPAIR INTERNAL, 0x1b140 REPAIR
 * SCANNER, 0x1b154 REPAIR TREADS, 0x1b168 REPAIR WEAPON, 0x1b17c and
 * 0x1b1ba both RESUME, then ROTATE, then SCAN FOR, SELF DESTRUCT, SWITCH
 * COMMLINK, TRANSMIT, TURN, UNLOCK), and RESUME sorts between REPAIR and
 * ROTATE.  Two optab slots carry the RESUME statement and their syntax runs
 * are the identical single byte 82: slot 51 at 0x1b17c pops the DO stack
 * only, and slot 0 -- this one -- pops it if there is anything on it and
 * otherwise restarts the program at tr_mem.  Ghidra reads them the same way
 * (SIM_OPCODE_00_RESUME and SIM_OPCODE_33_RETURN), and batlset.c already
 * notes that "69 is the call depth 0x19b28 bumps and 0x1b192 drops" --
 * 0x1b192 being the subqb inside 0x1b17c.  So the editor emits opcode 51
 * for a RESUME inside a DO body and opcode 0 for the one that ends the main
 * program, where falling off the end means starting again.
 *
 * COINED HERE, with the evidence:
 *   opresum 0x1b1ba  the RESUME opcode.  Named after its statement, the way
 *          turnlft/turnrgt/turndir and comoff/comon/transmit are, but
 *          prefixed: the bare name `resume' is already committed in
 *          resume.c for 0x1f268, the .SIP/.EIP reopen, and Alcyon keeps
 *          seven source characters, so `resume' here would collide
 *          outright.  `op' is this region's own prefix for interpreter
 *          pieces -- turntnk.c coined opval and opturn with it.
 *   rotlft 0x1b1e6, rotrgt 0x1b212, rotdir 0x1b23e -- after the statements
 *          NEW_SYN.DAT gives them, not after the file; the three differ
 *          inside seven characters.  They are deliberately parallel to
 *          turntnk.c's turnlft/turnrgt/turndir, which are the same three
 *          statements over the chassis.
 * COINED FOR SOMETHING OUTSIDE THIS MODULE, and provisional -- whichever
 * file owns each address should confirm the spelling:
 *   opret  0x1b17c  the RESUME that only returns: `if (tr_depth) { depth--;
 *          simpc = tr_seg[depth]; }'.  Its single call site in the whole
 *          image is 0x1b1cc, inside opresum, and it is also optab slot 51.
 *   oprot  0x18d26  the shared body of the ROTATE SCANNER opcodes, the twin
 *          of the opturn that turntnk.c coined for 0x18da0; turntnk.c says
 *          in as many words that 0x18d26 "wants the matching name when that
 *          half is reconstructed".  Five call sites: 0x1969a's twin 0x196bc
 *          (ALIGN SCANNER WITH TANK) and the four in the scanner run --
 *          0x1b208, 0x1b234, 0x1b24c here and 0x1b292 in rotxy.
 * NOT coined: opval 0x18392 is comlink.c's and turntnk.c's, curtnk 0x36eea
 * is batlset.c's and simexec.c's, simpc 0x36efe is simexec.c's (and a
 * BYTE * there, which is what the movel of a lea into it needs it to be),
 * and struct tnkrec below is turntnk.c's, verbatim -- rdbatl.c's record
 * with simexec.c's split of the two bytes at 68 into tr_wait and the call
 * depth.
 *
 * SHAPES THAT CARRY BYTES.  `curtnk->tr_reg[1] - opval()' and not the
 * subtraction the other way: the original calls, moves the result aside
 * with move.l d0,d1 and only then loads the register, which is the
 * right-operand-is-a-call register form; written the other way round it
 * cannot produce sub.w d1,d0 at all.  `simpc = curtnk->tr_mem' is the array
 * member taken as an address, lea 168(a0),a0 / move.l a0,simpc, and needs
 * -@memarra; without it the sum goes through d0 and the module is two bytes
 * long.  The if/else is braced neither way -- one inverted branch to the
 * else and one bra over it -- and the register load in the test is a bare
 * move.b with no ext.w, so tr_depth is read as a BYTE truth value and not
 * widened.
 *
 * BYTE-IDENTICAL: 156 bytes, and identical in all 156 once _opval, _opret,
 * _oprot, _curtnk and _simpc are resolved from the object's own symbol
 * table and relocation stream and patched in -- not merely consistent with
 * the mask.  The masked skeleton of the whole module occurs exactly once in
 * the 0x30b90 text, at 0x1b1ba, so no PINNED entry is needed.  Taken alone
 * opresum, rotlft and rotrgt each match only their own address, but rotdir
 * -- 24 bytes of link / jsr / move / jsr / addq / unlk / rts -- matches
 * 0x19b70 (DO), 0x1b23e and 0x1b6f0 (turndir) and would need pinning if it
 * were ever measured on its own.
 *
 * FLAGS: the round's base set plus -@leaidx, -@globidx and -@memarra.
 * -@leaidx and -@globidx are turntnk.c's, for the same two lines;
 * -@memarra is the third and is clrdest.c's, trnface.c's and scnlock.c's
 * already, here for `simpc = curtnk->tr_mem'.  Load-bearing, by dropping
 * each flag in turn and re-verifying: c168 -p -v -C -@leaidx -@globidx
 * -@memarra and c068 -s.  Every other flag in CGFLAGS, every flag in
 * ASFLAGS and all three OPTFLAGS are inert here and are kept only because
 * the region shares them.
 */
#include "portab.h"

EXTERN WORD opval();			/* 0x18392 -- fetch one operand */
EXTERN VOID opret();			/* 0x1b17c -- RESUME inside a DO body */
EXTERN VOID oprot();			/* 0x18d26 -- swing the scanner to a heading */

/*
 * The cybertank record, turntnk.c's, unchanged.  Only tr_depth, tr_mem and
 * tr_reg[1] -- the scanner heading -- are touched here.
 */
struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 -- the DO return stack */
	BYTE	tr_wait;		/* 68 */
	BYTE	tr_depth;		/* 69 -- how deep the DO stack is */
	BYTE	tr_reg[98];		/* 70 -- INVGet's register file */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank being run */
EXTERN BYTE *simpc;			/* 0x36efe -- its program counter */

/*
 * RESUME -- opcode 0.  Inside a DO body it returns; at the end of the main
 * program it starts the program over.
 */
VOID opresum()
{
	if (curtnk->tr_depth)
		opret();
	else
		simpc = curtnk->tr_mem;
}

/*
 * ROTATE * SCANNER LEFT <n> -- opcode 21.
 */
VOID rotlft()
{
	oprot(curtnk->tr_reg[1] - opval());
}

/*
 * ROTATE * SCANNER RIGHT <n> -- opcode 22.
 */
VOID rotrgt()
{
	oprot(curtnk->tr_reg[1] + opval());
}

/*
 * ROTATE * SCANNER TO <direction> -- opcode 23.
 */
VOID rotdir()
{
	oprot(opval());
}
