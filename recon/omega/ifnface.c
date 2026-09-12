/*
 * IFNFACE.C - five negated cybertank IF-opcodes, at 0x1a00a..0x1a0da.
 *
 * Five link a6 frames and no tail gap: nfacehq 0x1a00a (52), nfacenm
 * 0x1a03e (52), nfacexy 0x1a072 (38), nofuel 0x1a098 (28) and nokit
 * 0x1a0b4 (38), 208 bytes in all, between the unlk/rts at 0x1a006 that
 * closes IF TANK IS NOT ALIGNED WITH SCANNER (0x19fd6) and the link at
 * 0x1a0da that opens IF MOVEMENT IS NOT OBSTRUCTED.  The object emits no
 * .data and no .bss, so this module owns none of the 0x3300c..0x3306f
 * literal run and references no string.
 *
 * WHAT THEY ARE.  All five are entries in optab[], the 108-entry opcode
 * table at 0x32d2a that simexec.c dispatches through.  Each address
 * occurs exactly once in the whole image -- in its own optab slot, and
 * nowhere else -- which is what every optab leaf looks like, and why the
 * caller scan finds nothing.  tools/opcodes.py reads the statements
 * straight out of NEW_SYN.DAT through cmdtab (0x35a3c):
 *
 *   slot  optab entry  address   the statement the editor writes
 *    48     0x32dea    0x1a00a   IF TANK <the> IS NOT FACING ENEMY HQ THEN
 *    44     0x32dda    0x1a03e   IF TANK <the> IS NOT FACING <the> ENEMY
 *                                TANK THEN
 *    79     0x32e66    0x1a072   IF TANK NOT FACING <n> <n> THEN
 *    17     0x32d6e    0x1a098   IF FUEL <the> IS EMPTY THEN
 *    76     0x32e5a    0x1a0b4   IF <the> REPAIR KIT <the> IS UNAVAILABLE
 *                                THEN
 *
 * COINED HERE, all five from those statements the way trnface.c,
 * shlddwn.c and ifscan.c take theirs, none after the file, and all five
 * distinct inside Alcyon's seven significant source characters
 * (namecheck.py: no name hazards; nothing in the 232 committed modules
 * defines nfaceh*, nfacen*, nfacex*, nofuel* or nokit*):
 *   nfacehq 0x1a00a, nfacenm 0x1a03e, nfacexy 0x1a072 -- "not facing the
 *          enemy HQ / the enemy tank / a square".  Deliberately parallel
 *          to trnface.c's trnehq / trnenm / trntoxy, which are the TURN
 *          TO FACE members of the same three targets and are the same
 *          three shapes over turnxy instead of nfacing.
 *   nofuel 0x1a098 -- IF FUEL IS EMPTY.  Not `fuelmt'; `nofuel' says the
 *          same thing in plain words and pairs with nokit.
 *   nokit  0x1a0b4 -- IF REPAIR KIT IS UNAVAILABLE.
 * COINED HERE for something OUTSIDE this module, and therefore
 * PROVISIONAL -- whichever file owns 0x19c4a should confirm it:
 *   nfacing 0x19c4a -- `VOID nfacing(row, col) WORD row, col;', the
 *          negated-facing family's private evaluator.  Its three
 *          references in the whole image are 0x1a034, 0x1a068 and
 *          0x1a08e, which are exactly the three jsr's below and nothing
 *          else.  It computes dirto(tr_reg[23], tr_reg[22], row, col) & 7
 *          -- trnface.c's argument order for the tank's own row and
 *          column -- and hands simthen() the answer to `!= tr_reg[19]',
 *          the tank's heading.  Its mirror at 0x19be8 is the identical
 *          function with seq for sne and is called only from the three
 *          POSITIVE twins 0x19f0a, 0x19f3e and 0x19f72; naming that one
 *          is not mine to do.
 * NOT coined: simthen 0x19bcc is ifkey.c's, opval 0x18392 is comlink.c's,
 * curtnk 0x36eea is batlset.c's, and struct tnkrec with tr_reg at 70 is
 * rdbatl.c's / trnface.c's, verbatim.
 *
 * THE REGISTERS, all already fixed by committed modules.  tnkdist.c lays
 * the register file out as eight (X, Y, DIST) triples, of which 9/10/11
 * is ENEMY and 42/43/44 is ENEMYHQ; comlink.c relays the same two pairs
 * when it passes on a sighting.  So nfacehq reads 43 as the row and 42 as
 * the column and nfacenm reads 10 and 9 -- byte for byte the pairs
 * trnface.c's trnehq and trnenm read for the TURN TO FACE statements.
 * Register 18 is FUEL: simexec.c and tnkmove.c spend it through usefuel,
 * and the Python port's variable table has 0x12 FUEL.  Register 37 is
 * KITSLEFT, committed repair.c's -- repair() refuses to do anything
 * unless tr_reg[37] is non-zero and spends one on every call -- and the
 * Repair Kit is special item 2 there.
 *
 * TWO OF THESE FIVE ARE BROKEN IN THE SHIPPED GAME, and the bytes say so
 * as plainly as they do for ifops.c's wpnok.  nofuel never calls simthen,
 * so simpc is never stepped past the THEN branch and IF FUEL IS EMPTY
 * always falls into its body.  What is there is a compare and nothing
 * else: move.b 18(a0),d0 / ext.w d0 / cmp.w #0,d0 / unlk.  That is an
 * `if' with an empty statement for a body -- c168 emits the test and the
 * inverted branch, the branch's target is the very next label, and as68
 * deletes a branch whose displacement came out zero (see FLAGS).  Its
 * POSITIVE twin, IF FUEL IS REMAINING at 0x19f98, slot 16, is
 * byte-for-byte identical to it, all 28 bytes, which is the second
 * independent statement of the same fact: once the branch is gone the
 * relational's polarity leaves no trace, so `== 0' here and `!= 0' there
 * compile to the same object and the bytes cannot tell which way round
 * either was written.  `== 0' is chosen for EMPTY because that is what
 * the statement says.  The failure is the stray empty body, not the
 * operator.
 * nokit, by contrast, is correct and is the model for what nofuel should
 * have been: one simthen() call and nothing else.
 *
 * SHAPES THAT CARRY BYTES.
 *   nokit is `simthen(curtnk->tr_reg[37] == 0)' and not `simthen(!...)':
 *   the object works the condition out of the move.b's own flags with
 *   seq and no tst in between (0x1a0c2/0x1a0c6), which is the written
 *   relational against zero; `!x' loads and branches instead.  Its
 *   positive twin at 0x19fb4 (slot 75, IF REPAIR KIT IS AVAILABLE) is the
 *   bare register, `simthen(curtnk->tr_reg[37])' -- move.b / ext.w /
 *   push, no seq at all -- which is the same distinction shlddwn.c's
 *   enmnear records.
 *   nfacexy parks its first operand in a local: the p-code stream order
 *   is x then y and nfacing wants the row first, so `x = opval();
 *   nfacing(opval(), x)'.  That local is the whole of the link a6,#-2
 *   frame; written as nfacing(opval(), opval()) the two calls would push
 *   right to left with no local and the store-and-reload at 0x1a07c
 *   would be gone.  trnface.c's trntoxy is the identical shape.
 *
 * MODULE BOUNDARIES -- what the statement order does here, without
 * claiming a break.  The five slots in text order are 48, 44, 79, 17, 76.
 * The five functions immediately ABOVE this block, 0x19f0a, 0x19f3e,
 * 0x19f72, 0x19f98 and 0x19fb4, are slots 47, 43, 69, 16 and 75 -- the
 * POSITIVE twin of each of these five, in the same order, contiguous, and
 * ending one instruction before 0x1a00a.  So the mirror the brief
 * describes for 0x1a0da..0x1a268 against 0x1a592..0x1a97e happens a
 * second time and much more tightly here: a five-long positive run
 * directly abutting its own five-long negative run.  That makes the
 * ordering argument evidence AGAINST a boundary at 0x1a00a rather than
 * for one.  Two further facts point the same way: the function just below
 * the positive run, 0x19fd6 (slot 42, IF TANK IS NOT ALIGNED WITH
 * SCANNER), is itself a negated IF, so the negated run actually starts at
 * 0x19fd6 and not at 0x1a00a; and the helper these three facing opcodes
 * call, 0x19c4a, has no other reference in the image, which makes it this
 * group's private routine and puts its definition -- 0x3c0 bytes lower --
 * inside the same file on the usual "all references lie inside one
 * neighbour" test.  If 0x19c4a and 0x1a00a are concatenated the EXTERN
 * for nfacing goes away and no forward declaration is needed, the callee
 * being defined first.  The reference addresses are given above; the
 * concatenation test is the parent's to run.
 * The literal-adjacency test does not arise: this object has no .data.
 *
 * BYTE-IDENTICAL: 208 bytes, and identical in all 208 after every one of
 * the twelve relocations (seven _curtnk, three _nfacing, two _opval, one
 * _simthen -- twelve longwords) is resolved from the object's own symbol
 * table and relocation stream and the real addresses are patched in --
 * not merely consistent with the mask.
 * SKELETON SCAN.  The masked skeleton of the whole module occurs exactly
 * once in the 0x30b90 text, at 0x1a00a, so the MODULE needs no PINNED
 * entry.  Four of the five functions taken ALONE do:
 *     nfacehq  4 hits  0x19842 0x19f0a 0x1a00a 0x1b74e
 *     nfacenm  5 hits  0x19952 0x19f3e 0x1a03e 0x1b29c 0x1b782
 *     nfacexy  5 hits  0x199fa 0x19f72 0x1a072 0x1b2d0 0x1b7b6
 *     nofuel   2 hits  0x19f98 0x1a098
 *     nokit    1 hit   0x1a0b4
 * The first three counts are exactly the ones committed trnface.c
 * reported for its own trnehq, trnenm and trntoxy, from the other side.
 * nofuel's second hit is its positive twin, which is genuinely the same
 * 28 bytes.
 *
 * FLAGS: the region's base (c068 -s, c168 -p -v -i -b -k -y -z -h -C -q
 * -B -E -F -G -H -S -O -R -I, optimize -r -x -a) plus -@leaidx, the load
 * half of curtnk->tr_reg[k] that trnface.c, shlddwn.c and ifscan.c all
 * need, and as68 -j -q -r -m -g -- that is, the region's as68 set WITHOUT
 * -k.  Dropping -k is the one departure and it is load-bearing:
 *   as68 -k is what turns a branch whose displacement came out zero into
 *   a nop instead of deleting it.  nofuel's `if (...) ;' compiles to
 *   `bne L2' with `L2:' on the very next line; optimize's nextbra pass
 *   only removes an unconditional `bra' to the next label, so this one
 *   reaches as68 intact.  With -k the module is 210 bytes with a 4e71
 *   between the cmp and the unlk at 0x1a0b0 and 18 words out; without it
 *   as68 drops the branch and the module is 208 and exact.  No other
 *   function in the module is affected either way.
 * Drop-one, each flag removed on its own and re-verified: c068 -s (206
 * bytes, 14 words out), c168 -v (216, 12), -C (184, 63), -E (204, 21) and
 * -@leaidx (208, 24) all break the module.  Inert here and kept only
 * because the neighbouring files carry them: c168 -p -i -b -k -y -z -h -q
 * -B -F -G -H -S -O -R -I, all of as68's -j -q -r -m -g (including -r:
 * nothing is left to shorten once the one branch is gone) and all three
 * of optimize's -r -x -a.  Adding -@memarra, which trnface.c and
 * ifscan.c carry, is inert here -- nothing is stored.  No new flag was
 * needed or invented.
 */
#include "portab.h"

EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN VOID nfacing();			/* 0x19c4a -- THEN unless the tank faces a square */
EXTERN VOID simthen();			/* 0x19bcc -- take the THEN branch or skip it */

/*
 * The cybertank record, 170 bytes -- trnface.c's, unchanged.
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
 * IF TANK IS NOT FACING ENEMY HQ THEN -- opcode 48.
 */
VOID nfacehq()
{
	nfacing(curtnk->tr_reg[43], curtnk->tr_reg[42]);
}

/*
 * IF TANK IS NOT FACING THE ENEMY TANK THEN -- opcode 44.
 */
VOID nfacenm()
{
	nfacing(curtnk->tr_reg[10], curtnk->tr_reg[9]);
}

/*
 * IF TANK NOT FACING <x> <y> THEN -- opcode 79.
 */
VOID nfacexy()
{
	WORD	x;

	x = opval();
	nfacing(opval(), x);
}

/*
 * IF FUEL IS EMPTY THEN -- opcode 17.  The body is empty and simthen is
 * never called, so the statement always falls through into its THEN
 * branch; see the note above.
 */
VOID nofuel()
{
	if (curtnk->tr_reg[18] == 0)
		;
}

/*
 * IF THE REPAIR KIT IS UNAVAILABLE THEN -- opcode 76.
 */
VOID nokit()
{
	simthen(curtnk->tr_reg[37] == 0);
}
