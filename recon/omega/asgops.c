/*
 * The three assignment opcodes of the cybertank interpreter -- optab
 * (0x32d2a) slots 52, 54 and 55, the whole of 0x1ac64..0x1ad14.
 *
 * NEW_SYN.DAT renders them `?b1 = ?b0', `?b1 = ?b2 + ?b0' and
 * `?b1 = ?b2 - ?b0': a destination register, and one or two operands.
 * ?b1/?b2 are the variable class (cmdtab's TANKX, FUELLEVEL, ALLYDIR ...)
 * and ?b0 is the number-or-variable class, so the statements carry no
 * keyword of their own and there is nothing in the game's data to name
 * these functions after.  They are therefore prefixed `op', this region's
 * own prefix for interpreter pieces that a statement cannot name --
 * turntnk.c coined opval and opturn with it and rotscn.c coined opret,
 * oprot and opresum -- plus the operation: opasgn, opadd, opsub.
 *
 * NOT coined: opval 0x18392 is comlink.c's (movshld.c and rotface.c use
 * the spelling too) and simpc 0x36efe is simexec.c's, a BYTE * there.
 *
 * COINED FOR SOMETHING OUTSIDE THIS MODULE, and provisional -- whichever
 * file owns 0x18404 should confirm the spelling:
 *   opset  0x18404  opval's twin, the store half of the same pair: it sits
 *          immediately after opval in the text, it clamps its value to
 *          0..100 and writes it to curtnk->tr_reg[reg & 31], and its three
 *          references in the whole image are 0x1ac8a, 0x1acc8 and 0x1ad0a
 *          -- the three calls below and nothing else.  `VOID opset(reg,
 *          val) WORD reg, val;', register first: the destination byte is
 *          fetched and pushed last, which is the right-to-left push order
 *          for opset(reg, opval()).
 *
 * The three are referenced only from optab, at 0x32dfa, 0x32e02 and
 * 0x32e06 (= 0x32d2a + 4*52, 4*54, 4*55), so the caller graph says nothing
 * about the file boundary; the statement order does.  The opcode handlers
 * run alphabetically by statement and these three sit between LAUNCH
 * (0x1aa02) and LOCK (0x1ad14), which is where the author's own word for
 * an assignment -- LET -- would fall.  The same three shapes recur as
 * optab 64/66/67 (0x1a858, 0x1a8a2, 0x1a8fa), `IF ?b2 ?b3 ?b0 THEN' and
 * its + and - forms, in the same =, +, - order; that triple belongs to the
 * IF block and is not this file.
 *
 * SHAPES THAT CARRY BYTES.  The destination is `reg = *simpc++' into a
 * WORD -- move.b (a0),d0 / ext.w d0 / move.w d0,-2(a6), the signed BYTE
 * deref widened, exactly what simexec.c's `op = *simpc++' does.
 * opadd and opsub are deliberately NOT symmetric, and the asymmetry is in
 * the original bytes.  opadd is one expression, `opval() + opval()': with
 * -@bopvh the left call's result is parked as a long (move.l d0,-(sp)),
 * the right call's is moved aside with move.l d0,d1 and the left comes
 * back with move.l (sp)+,d0 before add.w d1,d0 -- tnkdist.c's
 * `abs(f() - g())' to the word.  opsub instead has a second local: `val =
 * opval(); opset(reg, val - opval())', which links -4 and stores the left
 * operand with move.w d0,-4(a6).  Written as `opval() - opval()' it
 * compiles to opadd's long spill and the module is 172 bytes with 33
 * mismatched; written with a local, opadd is 180 bytes with 101 mismatched.
 * Locals in declaration order, `WORD reg, val;' -- reg at -2, val at -4.
 *
 * BYTE-IDENTICAL: 176 bytes, and identical in all 176 once _opval, _opset
 * and _simpc are resolved from the object's own symbol table and
 * relocation stream and patched in -- not merely consistent with the mask.
 * The masked skeleton of the whole module occurs exactly once in the
 * 0x30b90 text, at 0x1ac64, and so does each of the three functions taken
 * alone (opasgn 48 bytes, opadd 62, opsub 66), so no PINNED entry is
 * needed for the module or for any function in it.
 *
 * FLAGS: the round's base set plus -@bopvh.  -@bopvh is existing -- prnt,
 * ctrtext, repair, tnkdist, butcatwd and prnsim pass it -- and is
 * load-bearing here for opadd's two-call add; without it c168 pushes a
 * word and adds against (sp)+ and the module is 172 bytes.  By dropping
 * each flag in turn and re-verifying, the load-bearing set is c168
 * -p -h -@bopvh and c068 -s.  Every other flag in CGFLAGS, every flag in
 * ASFLAGS and all three OPTFLAGS are inert here and are kept only because
 * the region shares them.
 */
#include "portab.h"

EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN VOID opset();			/* 0x18404 -- store one, clamped 0..100 */

EXTERN BYTE *simpc;			/* 0x36efe -- the tank's program counter */

/*
 * <var> = <value> -- opcode 52.
 */
VOID opasgn()
{
	WORD reg;

	reg = *simpc++;
	opset(reg, opval());
}

/*
 * <var> = <value> + <value> -- opcode 54.
 */
VOID opadd()
{
	WORD reg;

	reg = *simpc++;
	opset(reg, opval() + opval());
}

/*
 * <var> = <value> - <value> -- opcode 55.
 */
VOID opsub()
{
	WORD reg, val;

	reg = *simpc++;
	val = opval();
	opset(reg, val - opval());
}
