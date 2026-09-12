/*
 * IFNOT.C - four negated cybertank IF opcodes, at 0x1a1a6..0x1a268.
 *
 * Four link a6,#0 frames and no tail gap: nscnfnc 0x1a1a6 (66), nenmfnd
 * 0x1a1e8 (38), ntrdfnc 0x1a20e (44) and nwpnok 0x1a23a (46), 194 bytes
 * between the rts at 0x1a1a4 that closes IF TANK IS NOT BEING SCANNED
 * (0x1a12c) and the `link a6,#-2' at 0x1a268 that opens IF CLOSEST OBJECT
 * IS ENEMY HQ (slot 95).  The object emits no .data and no .bss, so this
 * module owns none of the 0x3300c..0x3306f literal run, references no
 * string, and bears neither way on the bracketed "one file owning
 * 0x3300c..0x3306f and text 0x1ca24..0x1ddba" -- which begins 10K above
 * this code anyway.
 *
 * WHAT THEY ARE.  All four are optab leaves.  optab is the 108-entry
 * table at 0x32d2a that simexec.c dispatches through, and a scan of the
 * whole 0x30b90 text plus the data segment finds each of the four
 * addresses exactly once, at its own optab slot and nowhere else:
 *
 *     slot  optab entry  address   statement (NEW_SYN.DAT through cmdtab)
 *      29     0x32d9e    0x1a1a6   IF SCANNER ?ab IS NOT FUNCTIONAL THEN
 *      60     0x32e1a    0x1a1e8   IF ?ab ENEMY TANK ?ab WAS NOT FOUND THEN
 *      15     0x32d66    0x1a20e   IF ?ab TANK TREADS ?ab ARE NOT
 *                                    FUNCTIONAL THEN
 *      32     0x32daa    0x1a23a   IF WEAPON ?ab IS NOT FUNCTIONAL THEN
 *
 * So there is no caller, no private helper, and nothing in the reference
 * graph that could bracket a file around them.
 *
 * EACH ONE IS A COMMITTED POSITIVE OPCODE WITH ONE RELATIONAL FLIPPED,
 * and the twin is what fixes the register, the threshold and the shape:
 *      0x1a1a6  <- ifscan.c  scnfunc 0x1a6a8  IF SCANNER IS FUNCTIONAL
 *      0x1a1e8  <- shlddwn.c enmfnd  0x1a788  IF ENEMY TANK WAS FOUND
 *      0x1a20e  <- ifrange.c trdfunc 0x1a82c  IF TANK TREADS ARE FUNCTIONAL
 *      0x1a23a  <- ifops.c   wpnok   0x1a956  IF WEAPON IS FUNCTIONAL
 * Register 4 is SCANDAMAGE (repops.c's REPAIR SCANNER target), 12 is the
 * enemy-tank-found latch one past the ENEMY 9/10/11 triple (shlddwn.c),
 * 24 is TREADDAMAGE and 28 is the weapon's condition (ifops.c); 100 is
 * the threshold at which the FUNCTIONAL family declares a system dead,
 * and tr_part[4] / tr_part[3] are the scanner and weapon part choices
 * from batlset.c, zero when nothing is fitted.
 *
 * COINED HERE.  The four names are the committed positive twin's name
 * with the statement's own NOT carried as a leading `n', truncated to
 * Alcyon's seven significant source characters -- scnfunc/enmfnd/trdfunc/
 * wpnok giving nscnfnc/nenmfnd/ntrdfnc/nwpnok.  They are derived from the
 * statements the way turntnk, trnface and comlink are, none is the file's
 * name, all four are distinct inside seven characters, and none collides
 * at seven characters with any function the 232 committed modules define
 * (checked against every definition in recon/omega/*.c; namecheck.py on
 * this directory reports no hazards).  NOT coined: simthen 0x19bcc is
 * committed ifkey.c's spelling, curtnk 0x36eea is batlset.c's, and struct
 * tnkrec is rdbatl.c's / shlddwn.c's, verbatim.
 *
 * SHAPES THAT CARRY BYTES, each measured against its alternative.
 *   nscnfnc is `>= 100 || !tr_part[4]', the operators spelled out and NOT
 *      `!(< 100 && tr_part[4])': the original has sge at 0x1a1be and bne
 *      at 0x1a1c2, and the De Morgan form assembles slt and beq -- same
 *      194 bytes, two words wrong.  It is exactly the first two thirds of
 *      ifscan.c's scnunlk, which writes the identical pair.
 *      `curtnk->tr_part[4] == 0' for the second term is byte-identical to
 *      `!curtnk->tr_part[4]'; the `!' is ifscan.c's spelling, so the
 *      choice is a reading, not a measurement.
 *   nenmfnd is `tr_reg[12] == 0' and NOT `!curtnk->tr_reg[12]': the
 *      original materialises the condition with seq and folds it into
 *      `and.w #1,d0', which is the `if (x==0) tests in place' rule; the
 *      `!' form loads, ext.w's and tests and gives 198 bytes.  Same
 *      distinction shlddwn.c draws between its shlddwn and shldup.
 *   ntrdfnc is ifrange.c's trdfunc with the relational flipped, `>= 100';
 *      `!(tr_reg[24] < 100)' is byte-identical, so `>=' is the reading.
 *   nwpnok IS BROKEN IN THE SHIPPED GAME, exactly as its positive twin is.
 *      Committed ifops.c establishes the reading for the pair: neither
 *      slot 31 nor slot 32 calls simthen at all, so simpc is never
 *      stepped past the THEN branch and both statements always fall into
 *      their bodies.  What is there instead is a char-returning function
 *      that hands back the weapon part index when the weapon condition is
 *      under 100 and returns nothing otherwise -- and ifops.c predicted
 *      this function to the byte: "writing it as `if (reg[28] < 100)
 *      return (part[3]);' puts the optimizer's nop back and produces
 *      0x1a23a's 46 bytes instead of these 44".  It does; that nop is at
 *      0x1a262.  Bracing the single return is byte-identical, so the
 *      unbraced form is the reading.
 *
 * BYTE-IDENTICAL: 194 bytes, and identical in all 194 -- not merely
 * consistent with the mask -- after every one of the nine external
 * references (eight _curtnk, one _simthen) is resolved from the object's
 * own symbol table and relocation stream and the longwords patched in.
 * The masked skeleton of the module occurs exactly once in the 0x30b90
 * text, at 0x1a1a6, and so does each function taken alone: nscnfnc
 * matches only 0x1a1a6, nenmfnd only 0x1a1e8, ntrdfnc only 0x1a20e and
 * nwpnok only 0x1a23a.  The register subscript is an unmasked literal in
 * every one of them, which is what keeps them apart from the positive
 * twins of the same shape.  No PINNED entry is needed.
 *
 * Flags: the round's base (c068 -s, optimize -r -x -a, as68 -j -k -q -r
 * -m -g) plus -@leaidx and -1, both existing and both load-bearing.  By
 * dropping every flag in all four lists one at a time and re-verifying,
 * the load-bearing set is c168 -v (75 mismatches without it), -C (64),
 * -E (68), -H (63), -@leaidx (24) and -1 (5); c068 -s (54); as68 -k (3).
 * -@leaidx is what puts `lea 70(a0),a0 / move.b 4(a0),d0' in front of
 * every curtnk->tr_reg[k] instead of move.w #70,d0 and an indexed load,
 * ifscan.c's, ifrange.c's and ifops.c's need for the same shape, and it
 * fires in all four functions.  -1 drops the ext.w on nwpnok's char
 * return value, ifops.c's need for the twin.  Inert here, dropped one at
 * a time, and kept only because the neighbouring files carry them: c168
 * -p -i -b -k -y -z -h -q -B -F -G -S -O -R -I, optimize -r -x -a, and
 * as68 -j -q -r -m -g.  Adding ifscan.c's -@memarra, ifscan.c's c068 -c
 * or as68 -x changes nothing; adding shlddwn.c's -@notcc costs 63 words,
 * because there is no && in value context here for it to act on.  No
 * forward branch in the module is width-sensitive: dropping as68 -r
 * changes nothing.
 *
 * BOUNDARIES.  The brief's warning holds exactly: the statement order
 * across this block is SCANNER NOT FUNCTIONAL, ENEMY TANK NOT FOUND, TANK
 * TREADS NOT FUNCTIONAL, WEAPON NOT FUNCTIONAL -- not alphabetical, and
 * the same non-alphabetical order the four positive twins appear in
 * (0x1a6a8, 0x1a788, 0x1a82c, 0x1a956), which is the editor's statement
 * menu.  Taken literally the alphabetical test would cut at 0x1a1e8 and
 * again at 0x1a23a, i.e. between adjacent members, so it proves nothing
 * here; no boundary is declared from it.  The only structural evidence
 * this module can offer is negative: every one of the four is an optab
 * leaf with exactly one reference in the image (0x32d9e, 0x32e1a,
 * 0x32d66, 0x32daa), there is no data to place, and nothing points into
 * the block, so the reference graph cannot bracket a file either.  The
 * likely file is the whole negated-IF run 0x1a0da..0x1a268 -- the seven
 * negatives that are an order-preserving subsequence of the positive
 * block -- and extending this module downward is cheap: it declares only
 * simthen and curtnk, which every neighbour in that run shares.  The
 * concatenation test is the parent's; this module does not declare the
 * merge.
 */
#include "portab.h"

EXTERN VOID simthen();			/* 0x19bcc -- take the THEN branch or skip it */

/*
 * The cybertank record, 170 bytes -- rdbatl.c's, unchanged.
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
 * IF SCANNER * IS NOT FUNCTIONAL THEN -- opcode 29.  Dead scanner, or no
 * scanner fitted at all.
 */
VOID nscnfnc()
{
	simthen(curtnk->tr_reg[4] >= 100 || !curtnk->tr_part[4]);
}

/*
 * IF * ENEMY TANK * WAS NOT FOUND THEN -- opcode 60.
 */
VOID nenmfnd()
{
	simthen(curtnk->tr_reg[12] == 0);
}

/*
 * IF * TANK TREADS * ARE NOT FUNCTIONAL THEN -- opcode 15.
 */
VOID ntrdfnc()
{
	simthen(curtnk->tr_reg[24] >= 100);
}

/*
 * IF WEAPON * IS NOT FUNCTIONAL THEN -- opcode 32.  It never calls
 * simthen; see the note above, and ifops.c's on its twin.
 */
BYTE nwpnok()
{
	if (curtnk->tr_reg[28] < 100)
		return (curtnk->tr_part[3]);
}
