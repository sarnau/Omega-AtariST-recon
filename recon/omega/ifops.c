/*
 * IFOPS.C - three cybertank IF opcodes, at 0x1a8a2..0x1a982.
 *
 * Three link a6 frames and no tail gap: ifadd 0x1a8a2 (88, link a6,#-4),
 * ifsub 0x1a8fa (92, link a6,#-6) and wpnok 0x1a956 (44, link a6,#0),
 * 224 bytes, between the rts at 0x1a8a0 that closes the IF <v> <rel> <w>
 * THEN handler at 0x1a858 and the link at 0x1a982 that opens committed
 * jamscan.c (jamscan.c's own header brackets it from the other side: "0x1a980
 * is the rts of the function above (IF WEAPON IS FUNCTIONAL, 0x1a956)").
 * The object carries no data and no bss, so this module owns none of the
 * 0x3300c..0x3306f literal run and the adjacency argument does not arise.
 *
 * WHAT THEY ARE.  All three are optab leaves -- optab is the 108-entry table
 * at 0x32d2a that simexec.c dispatches through -- so nothing in the 0x30b90
 * text calls any of them and the caller scan finds nothing.  Their only
 * references in the image are the three longs at 0x32e32, 0x32e36 and
 * 0x32da6, which are 0x32d2a + 4*66, 4*67 and 4*31.  tools/opcodes.py renders
 * NEW_SYN.DAT through cmdtab (0x35a3c) and gives those slots:
 *
 *     66   0x1a8a2   IF ?b2 ?b3 ?b2 + ?b0 THEN          ifadd
 *     67   0x1a8fa   IF ?b2 ?b3 ?b2 - ?b0 THEN          ifsub
 *     31   0x1a956   IF WEAPON ?ab IS FUNCTIONAL THEN   wpnok
 *
 * COINED HERE, with the evidence:
 *   ifadd  0x1a8a2, ifsub 0x1a8fa -- from the statements, not from the file.
 *          Slots 64/66/67 are the IF block's copy of the =, + and - triple
 *          committed asgops.c holds for slots 52/54/55, and asgops.c says so
 *          itself ("The same three shapes recur as optab 64/66/67 (0x1a858,
 *          0x1a8a2, 0x1a8fa) ... that triple belongs to the IF block and is
 *          not this file").  These two are deliberately parallel to its opadd
 *          and opsub, with the keyword the statement does have -- IF -- in
 *          place of the `op' fallback asgops.c needed because an assignment
 *          statement carries no keyword at all.  Slot 64 at 0x1a858 is the
 *          base form and wants ifrel on the same model; it is outside this
 *          range, so treat that spelling as provisional.
 *   wpnok  0x1a956 -- "the weapon is functional", from the statement, in the
 *          family the neighbouring handlers already read as: 0x1a6a8 IF
 *          SCANNER IS FUNCTIONAL, 0x1a82c IF TANK TREADS ARE FUNCTIONAL and
 *          0x1a23a IF WEAPON IS NOT FUNCTIONAL are the same shape over
 *          registers 4, 24 and 28.
 *   oprel  0x18504 -- PROVISIONAL, and for something outside this module:
 *          whichever file owns 0x18392..0x185b4 should confirm it.  It is
 *          `WORD oprel(v, rel, w) WORD v, rel, w;', a c068 -j switch on rel
 *          with cases 0..5 -- ==, !=, <, >, >=, <= -- returning 0 or 1 and 0
 *          for an unknown operator, and it masks v and w to 0..255 on entry.
 *          Its three callers in the whole image are 0x1a88a, 0x1a8e2 and
 *          0x1a93e, which are the slot 64/66/67 triple and nothing else, so it
 *          is that triple's private evaluator; it sits among the interpreter
 *          primitives beside opval 0x18392, asgops.c's opset 0x18404 and
 *          simexec.c's usefuel 0x185b4, which is where the `op' prefix comes
 *          from.  NOT coined: opval 0x18392 is comlink.c's, simthen 0x19bcc is
 *          ifkey.c's, simpc 0x36efe is simexec.c's and curtnk 0x36eea is
 *          batlset.c's; struct tnkrec is rdbatl.c's/rotface.c's, verbatim.
 *
 * SHAPES THAT CARRY BYTES.
 * The operator byte is `rel = *simpc++' into a WORD -- move.b (a0),d0 /
 * ext.w d0 / move.w d0,-4(a6), the signed BYTE deref widened -- the same
 * fetch asgops.c's `reg = *simpc++' and simexec.c's `op = *simpc++' make, and
 * unlike ifkey.c's it is NOT masked with 127.
 * ifadd and ifsub are NOT symmetric, exactly as asgops.c's opadd and opsub
 * are not: ifadd is one expression, `opval() + opval()', where -@bopvh parks
 * the left call as a long (move.l d0,-(sp) / move.l d0,d1 / move.l (sp)+,d0 /
 * add.w d1,d0) and the frame is link a6,#-4; ifsub has a real third local and
 * links -6, storing the left operand with move.w d0,-6(a6) before sub.w
 * d1,d0.  Written the other way round each loses those bytes.  Locals in
 * declaration order, first nearest the frame pointer: v at -2, rel at -4, and
 * in ifsub w at -6.
 * `simthen((BYTE) oprel(...))' and not a BYTE-returning oprel: the cast is
 * what puts ext.w d0 between the jsr and the push.  Alcyon drops the widening
 * for a function DECLARED char -- `g(fb())' compiles with no ext.w -- and
 * emits it only for a cast applied to an int-valued call, which is the
 * original's `jsr _opcmp / ext.w d0 / move.w d0,-(sp)'.  ifkey.c casts
 * simthen's argument the same way (`simthen((BYTE) -1)').
 *
 * wpnok IS BROKEN IN THE SHIPPED GAME, and the bytes say so plainly.  Every
 * other IF handler ends `... push / jsr simthen / addq.l #2,sp'; this one
 * never calls simthen at all, so simpc is never stepped past the THEN branch
 * and the statement always falls into its body.  What is there instead is a
 * char-returning function: it hands back curtnk->tr_part[3], the weapon part
 * index, when curtnk->tr_reg[28] -- the weapon condition, which the FUNCTIONAL
 * family everywhere compares against 100 -- is below 100, and returns nothing
 * otherwise.  Its twin at 0x1a23a, optab slot 32, IF WEAPON IS NOT FUNCTIONAL,
 * is the identical test with the identical polarity and differs only by the
 * nop the other statement order leaves, so slots 31 and 32 compute the same
 * thing and neither of them branches.  The reconstruction follows the bytes:
 * BYTE, a bare `return;' on the failing arm and `return (...);' as the last
 * statement, which is what leaves the load with no ext.w (c168 -1), no bra
 * and no nop.  Writing it as `if (reg[28] < 100) return (part[3]);' puts the
 * optimizer's nop back and produces 0x1a23a's 46 bytes instead of these 44.
 *
 * No string literals are referenced.
 *
 * BYTE-IDENTICAL: 224 bytes, and identical in all 224 once _opval, _opcmp,
 * _simthen, _simpc and _curtnk are resolved from the object's own symbol
 * table and relocation stream and the thirteen external longwords patched in
 * -- not merely consistent with the mask.  The masked skeleton of the module
 * occurs exactly once in the 0x30b90 text, at 0x1a8a2, and so does each
 * function taken alone: ifadd matches only 0x1a8a2, ifsub only 0x1a8fa and
 * wpnok only 0x1a956.  No PINNED entry is needed for the module or for any
 * function in it.
 *
 * FLAGS: the round's base set plus -@leaidx, -@bopvh and -1, all three
 * existing and all three load-bearing.  -@leaidx puts the lea of the 70- and
 * 9-byte member offsets in front of the constant subscript (rotface.c's and
 * clrdest.c's need); without it wpnok is still 44 bytes but 8 are wrong.
 * -@bopvh keeps both hard operands of the add and the subtract in registers,
 * asgops.c's need for the identical opval() + opval(); without it c168 pushes
 * a word and adds against (sp)+ and the module is 220 bytes.  -1 drops the
 * ext.w on a char return value (interf.c: "24 byte returns go without it and
 * 2 with"); without it wpnok is 226 bytes and 4 out.  By dropping each flag in
 * turn and re-verifying, the load-bearing set is c168 -h -C -E -@leaidx
 * -@bopvh -1.  Every other CGFLAGS flag, c068 -s, every ASFLAGS flag and all
 * three OPTFLAGS are inert here and are kept only because the region shares
 * them.
 */
#include "portab.h"

EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN WORD oprel();			/* 0x18504 -- apply a relational operator */
EXTERN VOID simthen();			/* 0x19bcc -- take the THEN branch or skip it */

/*
 * The cybertank record, 170 bytes -- rotface.c's, unchanged.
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
EXTERN BYTE *simpc;			/* 0x36efe -- the tank's program counter */

/*
 * IF <var> <rel> <value> + <value> THEN -- opcode 66.
 */
VOID ifadd()
{
	WORD	v;
	WORD	rel;

	v = opval();
	rel = *simpc++;
	simthen((BYTE) oprel(v, rel, opval() + opval()));
}

/*
 * IF <var> <rel> <value> - <value> THEN -- opcode 67.
 */
VOID ifsub()
{
	WORD	v;
	WORD	rel;
	WORD	w;

	v = opval();
	rel = *simpc++;
	w = opval();
	simthen((BYTE) oprel(v, rel, w - opval()));
}

/*
 * IF WEAPON IS FUNCTIONAL THEN -- opcode 31.  It never calls simthen; see
 * the note above.
 */
BYTE wpnok()
{
	if (curtnk->tr_reg[28] >= 100)
		return;
	return (curtnk->tr_part[3]);
}
