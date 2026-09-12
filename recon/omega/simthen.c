/*
 * SIMTHEN.C - the THEN-branch taker, its two facing evaluators and the
 * twenty IF-opcodes built on them, at 0x19bcc..0x1a1a6.
 *
 * Twenty-two link a6 frames and no tail gap, 1498 bytes, between the rts
 * at 0x19bca that closes BRANCH TO (0x19b88, opcode 49) and the link at
 * 0x1a1a6 that opens committed ifnot.c.  Four agents reconstructed
 * fragments of this range independently -- 0x19bcc, 0x19ce0, 0x19e40 and
 * 0x19f0a -- and two earlier rounds had already committed 0x1a00a and
 * 0x1a0da as their own modules.  All six concatenate in address order
 * byte-identical under one flag set, so this is one file and the two
 * earlier registrations were fragments of it.  The object emits no .data
 * and no .bss.
 *
 * WHERE THE FILE ENDS, and this is the strongest boundary evidence this
 * project has had: the break at 0x1a1a6 is a FLAG CONFLICT, not merely a
 * frame edge.  This file needs c168 -@notcc -- the flag that makes an &&
 * in value context re-materialise its condition with sne before and #1 --
 * and committed ifnot.c is BROKEN by that same flag (198 bytes for 194,
 * first wrong word at 0x1a1c2).  Two adjacent runs of code that cannot
 * be compiled by one command line cannot have been one source file.
 * Everything below 0x19bcc is still open: BRANCH TO at 0x19b88 calls into
 * this file and concatenating upward would be legal C.
 *
 * WHAT THEY ARE.  simthen is the busiest leaf in the region: every IF
 * opcode in the game ends by handing it one truth value, and it either
 * executes the THEN branch or steps simpc over the two-byte branch target
 * and falls through.  It has 46 references in the image, 37 of them
 * inside ten already-committed objects, every one of which declares
 * `EXTERN VOID simthen()' -- so the spelling is not ours to choose, and
 * `VOID simthen(cond) BYTE cond;' is what those ten already assume.  BYTE
 * is proven and not decorative: `WORD cond' gives move.w 8(a6),d0 where
 * the binary has move.b 9(a6),d0.
 *
 * Taking the branch is NOT open-coded here.  simthen calls the BRANCH TO
 * opcode handler at 0x19b88 -- the same routine the statement BRANCH TO
 * <label> dispatches to, optab slot 49 -- which is why THEN and BRANCH TO
 * share the high-bit "call a segment" convention.  That name is
 * provisional until the file owning 0x19b88 is reconstructed; two agents
 * reached this range with two different spellings for it (`branch' and
 * `brnchto') and they are reconciled here to one, because two names for
 * one address is exactly the hazard that has silently broken links in
 * this project before.
 *
 * facing 0x19be8 and nfacing 0x19c4a are the same function with seq
 * against sne: each works out dirto(tr_reg[23], tr_reg[22], row, col) & 7
 * -- turntnk.c's and rotface.c's argument order for the tank's own row
 * and column -- and asks whether it equals tr_reg[19], the hull heading.
 * committed ifnface.c named nfacing and left it provisional; this file
 * confirms it and coins facing on the same model.  Between them their
 * only six references in the image are the six facing opcodes here.
 *
 * The other twenty are optab leaves -- entries in the 108-entry table at
 * 0x32d2a that simexec.c dispatches through, each referenced exactly once
 * in text plus data, by its own slot.  tools/opcodes.py reads the
 * statements out of NEW_SYN.DAT through cmdtab (0x35a3c):
 *
 *   slot  address   statement                              name
 *    41   0x19cac   IF TANK IS ALIGNED WITH SCANNER        alignsc
 *   102   0x19ce0   IF ALLY TANK <n> IS ACTIVE             alyact
 *   103   0x19d90   IF ALLY TANK <n> IS INACTIVE           alyinac
 *    65   0x19e40   IF ENEMY HQ WAS FOUND                  ehqfnd
 *   100   0x19e62   IF ENEMY HQ IS WITHIN WEAPON RANGE     ehqnear
 *    68   0x19ea2   IF ENEMY HQ WAS NOT FOUND              ehqnfnd
 *   101   0x19ec8   IF ENEMY HQ IS BEYOND WEAPON RANGE     ehqbeyd
 *    47   0x19f0a   IF TANK IS FACING ENEMY HQ             facehq
 *    43   0x19f3e   IF TANK IS FACING ENEMY TANK           facenm
 *    69   0x19f72   IF TANK FACING <x> <y>                 facexy
 *    16   0x19f98   IF FUEL IS REMAINING                   hasfuel
 *    75   0x19fb4   IF REPAIR KIT IS AVAILABLE             haskit
 *    42   0x19fd6   IF TANK IS NOT ALIGNED WITH SCANNER    nalign
 *    48   0x1a00a   IF TANK IS NOT FACING ENEMY HQ         nfacehq
 *    44   0x1a03e   IF TANK IS NOT FACING ENEMY TANK       nfacenm
 *    79   0x1a072   IF TANK NOT FACING <x> <y>             nfacexy
 *    17   0x1a098   IF FUEL IS EMPTY                       nofuel
 *    76   0x1a0b4   IF REPAIR KIT IS UNAVAILABLE           nokit
 *    40   0x1a0da   IF MOVEMENT IS NOT OBSTRUCTED          notobst
 *    46   0x1a106   IF REMOTE SCANNER IS UNAVAILABLE       remunav
 *     9   0x1a12c   IF TANK IS NOT BEING SCANNED           notscan
 *
 * POLARITY DOES NOT MARK FILE BOUNDARIES, and this file is the proof by
 * exhibition: positives and negatives alternate through it four separate
 * times.  The ENEMY HQ quadruple interleaves two of each; the facing five
 * are positives running straight into their own five negatives with no
 * gap; nalign, between them, is itself a negated test; and alignsc, its
 * positive twin, sits 0x32a bytes lower.  Earlier rounds treated a change
 * of polarity as a possible break, and it is not one.
 *
 * TWO MORE OPCODES ARE BROKEN IN THE SHIPPED GAME, bringing the count to
 * four.  IF FUEL IS REMAINING (0x19f98) and IF FUEL IS EMPTY (0x1a098)
 * are byte-for-byte identical in all 28 bytes: neither calls simthen, so
 * simpc is never stepped past the THEN branch and both always fall into
 * their bodies.  What is there is a compare and nothing else -- an `if'
 * with an empty statement, whose inverted branch targets the very next
 * label, which as68 then deletes (see FLAGS).  Their being identical is
 * what proves the diagnosis: once the branch is gone the relational's
 * polarity leaves no trace, so the bytes cannot say which spelling was
 * written, and each is written to match its own statement.  The other two
 * are both halves of IF WEAPON IS FUNCTIONAL, in committed ifops.c and
 * ifnot.c.
 *
 * AND THE ALLY PAIR IS WRONG TWICE OVER.  alyact and alyinac do not call
 * simthen at all -- they inline its job and get it wrong in two separate
 * ways.  brnchto() is called from inside the roster loop with no break,
 * so two matching allies branch twice; and `simpc += 2' runs
 * unconditionally at the end, after brnchto has already stored the
 * target, so a taken branch lands two bytes past where it should.  Their
 * operand guard is vacuous as well: `n != 0 || n < 8' is true for every
 * n, so the loop always runs.  The && the author plainly meant compiles
 * to the same 1498 bytes with exactly two words different, and the bytes
 * are followed.
 *
 * THE REGISTERS, every one fixed by a committed module.  1 is SCANDIR and
 * 19 TANKDIR, so "aligned with scanner" is literally one heading against
 * the other -- and c168 keeps that compare at byte width, cmp.b with no
 * ext.w, because both sides are written BYTE lvalues, where the facing
 * tests have a WORD left operand and so do carry the ext.w.  22/23 are
 * TANKX/TANKY (turntnk.c, rotface.c), 9/10/11 ENEMY, 42/43/44 ENEMYHQ,
 * 18 FUEL, 37 KITSLEFT (repair.c), 15 OBSTACLEDIST, 38 REMOTESLEFT, and
 * 61 the "gone" flag (scnlock.c, explode.c, endbatl.c).
 *
 * WAS FOUND READS 42, THE X COORDINATE, NOT A FOUND LATCH.  OBJ 5/6/7 has
 * its latch at 8 and ENEMY 9/10/11 has one at 12, but 45 is RANDOMNUM:
 * the ENEMYHQ triple has none, so "was found" is the column being
 * non-zero.  committed tnkdist.c keeps the same invariant from the other
 * end, storing zero into DIST whenever X is zero.
 *
 * THE IBM PORT IS WRONG ON SLOT 9.  Its op_if_not_being_scanned is
 * `not _is_being_scanned(...)', which answers TRUE for a tank carrying no
 * Listener where these bytes answer FALSE.  Second port disagreement
 * after op_lock_scanner.
 *
 * SHAPES THAT CARRY BYTES.
 *   The relational's operand ORDER is the expensive half: written
 *   `tr_reg[19] == (dirto(...) & 7)' the file comes out 90 words wrong,
 *   because c168 then has to park the register load across the call.
 *   Computed side first.
 *   On a BYTE in value context `x == 0' is not `!x': the ! operator
 *   promotes first and costs an ext.w and a tst.b.
 *   haskit is the bare register and its twin nokit is `== 0', which is
 *   what adds the seq and the and #1.
 *   facexy parks its first operand in a local because the p-code stream
 *   order is x then y and facing wants the row first.
 *
 * BYTE-IDENTICAL: 1498 bytes, and identical in all 1498 once every
 * external is resolved from the object's own symbol table and relocation
 * stream and patched in.  The module's masked skeleton occurs exactly
 * once in the 0x30b90 text.  Taken alone, eight of the twenty-two
 * functions would need pins -- facehq matches 4 addresses, facenm 5,
 * facexy 5, hasfuel 2, and their four negated twins the same -- but the
 * module does not.
 *
 * FLAGS: the base plus c068 -c (notscan's char locals packed one to a
 * byte) and c168 -@leaidx, -@memarra, -@notcc and -@idxreg, with as68 -k
 * DROPPED.  -k is what turns a zero-displacement branch into a nop
 * instead of deleting it, and the two dead fuel opcodes need the
 * deletion; optimize's nextbra pass only removes an unconditional bra to
 * the next label, so a conditional one reaches as68 intact.  -@memarra is
 * wanted by alignsc and nalign, the only functions that load
 * curtnk->tr_reg[] twice in one expression -- -@leaidx gets the first
 * load and without -@memarra the second comes out adda.l #70,a0 where the
 * original has lea 70(a0),a0.  -@relcidx, -@cmpidx, -@leaadd, -@memarr,
 * -@idxadd, -@idxchar and -@ptridx were all tested on that shape first
 * and none of them moves it.
 */
#include "portab.h"

EXTERN WORD dirto();			/* 0x158ca -- the eight-way heading test */
EXTERN VOID brnchto();			/* 0x19b88 -- BRANCH TO, opcode 49 */
EXTERN BYTE *simpc;			/* 0x36efe -- the p-code cursor */
EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */
EXTERN BYTE *simpc;			/* 0x36efe -- the tank's program counter */
EXTERN WORD simcur;			/* 0x36f02 -- the running tank's number */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in the roster */
EXTERN BYTE tkteams[];			/* 0x3901b -- team and place, a nibble each */
EXTERN VOID simthen();			/* 0x19bcc -- take the THEN branch or skip it */

/*
 * The cybertank record, 170 bytes -- rdbatl.c's / trnface.c's, verbatim.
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
 * Take the THEN branch, or step simpc past the two-byte branch target.
 * Every IF opcode in the game ends here; ten committed modules call it.
 */
VOID simthen(cond)
BYTE cond;
{
	if (cond)
		brnchto();
	else
		simpc += 2;
}

/*
 * THEN if the tank faces a square.  Private to the three positive facing
 * opcodes at 0x19f0a, 0x19f3e and 0x19f72, which are below this file.
 */
VOID facing(row, col)
WORD row;
WORD col;
{
	simthen((dirto(curtnk->tr_reg[23], curtnk->tr_reg[22], row, col) & 7)
		== curtnk->tr_reg[19]);
}

/*
 * THEN unless the tank faces a square -- the same test with the answer
 * the other way up.  Committed ifnface.c's three opcodes are its only
 * callers and it is that file that names it.
 */
VOID nfacing(row, col)
WORD row;
WORD col;
{
	simthen((dirto(curtnk->tr_reg[23], curtnk->tr_reg[22], row, col) & 7)
		!= curtnk->tr_reg[19]);
}

/*
 * IF TANK IS ALIGNED WITH SCANNER THEN -- opcode 41.
 */
VOID alignsc()
{
	simthen(curtnk->tr_reg[1] == curtnk->tr_reg[19]);
}

/*
 * IF ALLY TANK <n> IS ACTIVE THEN -- opcode 102.  Walk the roster for a
 * tank on our own team whose place within it is the operand, and take the
 * THEN branch when that tank is still standing.
 */
VOID alyact()
{
	WORD	n;
	WORD	team;
	WORD	i;

	n = opval();
	team = tkteams[simcur] & 15;
	if (n != 0 || n < 8 || team)
		for (i = 0; i < numtank; i++)
			if ((tkteams[i] & 15) == (team & 15)
			    && (tkteams[i] >> 4) == n
			    && !INVGet(i, 61))
				brnchto();
	simpc += 2;
}

/*
 * IF ALLY TANK <n> IS INACTIVE THEN -- opcode 103.  The same walk, and
 * the branch is taken when that team-mate is gone.
 */
VOID alyinac()
{
	WORD	n;
	WORD	team;
	WORD	i;

	n = opval();
	team = tkteams[simcur] & 15;
	if (n != 0 || n < 8 || team)
		for (i = 0; i < numtank; i++)
			if ((tkteams[i] & 15) == (team & 15)
			    && (tkteams[i] >> 4) == n
			    && INVGet(i, 61))
				brnchto();
	simpc += 2;
}

/*
 * IF ENEMY HQ * WAS FOUND THEN -- opcode 65.  Register 42 is ENEMYHQX;
 * the triple has no found latch, so a non-zero column is the sighting.
 */
VOID ehqfnd()
{
	simthen(curtnk->tr_reg[42]);
}

/*
 * IF ENEMY HQ * IS WITHIN * WEAPON RANGE THEN -- opcode 100.
 */
VOID ehqnear()
{
	simthen(curtnk->tr_reg[44] && curtnk->tr_reg[44] <= 4);
}

/*
 * IF ENEMY HQ * WAS NOT FOUND THEN -- opcode 68.
 */
VOID ehqnfnd()
{
	simthen(curtnk->tr_reg[42] == 0);
}

/*
 * IF ENEMY HQ * IS BEYOND * WEAPON RANGE THEN -- opcode 101.  Nothing
 * sighted (range zero) answers TRUE here and FALSE to IS WITHIN.
 */
VOID ehqbeyd()
{
	simthen(curtnk->tr_reg[44] == 0 || curtnk->tr_reg[44] > 4);
}

/*
 * IF TANK IS FACING ENEMY HQ THEN -- opcode 47.
 */
VOID facehq()
{
	facing(curtnk->tr_reg[43], curtnk->tr_reg[42]);
}

/*
 * IF TANK IS FACING THE ENEMY TANK THEN -- opcode 43.
 */
VOID facenm()
{
	facing(curtnk->tr_reg[10], curtnk->tr_reg[9]);
}

/*
 * IF TANK FACING <x> <y> THEN -- opcode 69.
 */
VOID facexy()
{
	WORD	x;

	x = opval();
	facing(opval(), x);
}

/*
 * IF FUEL IS REMAINING THEN -- opcode 16.  The body is empty and simthen
 * is never called, so the statement always falls through into its THEN
 * branch; see the note above.
 */
VOID hasfuel()
{
	if (curtnk->tr_reg[18] != 0)
		;
}

/*
 * IF THE REPAIR KIT IS AVAILABLE THEN -- opcode 75.
 */
VOID haskit()
{
	simthen(curtnk->tr_reg[37]);
}

/*
 * IF TANK IS NOT ALIGNED WITH SCANNER THEN -- opcode 42.  Register 1 is
 * the scanner heading, register 19 the tank's own.
 */
VOID nalign()
{
	simthen(curtnk->tr_reg[1] != curtnk->tr_reg[19]);
}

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

/*
 * IF MOVEMENT IS NOT OBSTRUCTED THEN -- opcode 40.  The obstruction the
 * last DETECT left is not in the very next cell.
 */
VOID notobst()
{
	simthen(curtnk->tr_reg[15] != 1);
}

/*
 * IF REMOTE SCANNER IS UNAVAILABLE THEN -- opcode 46.  None left to
 * launch.
 */
VOID remunav()
{
	simthen(curtnk->tr_reg[38] == 0);
}

/*
 * IF TANK IS NOT BEING SCANNED THEN -- opcode 9.  Ask every tank on the
 * roster what its scanner is locked on, and answer TRUE only when none of
 * them names us.  Without the Listener the tank cannot tell, and the
 * answer is FALSE.
 */
VOID notscan()
{
	WORD	i;
	WORD	lock;
	BYTE	found;

	if (!curtnk->tr_spcl[4])
		found = 0;
	else {
		found = -1;
		for (i = 0; i < numtank; i++)
			if ((lock = INVGet(i, 59)) && (lock & 15) == simcur) {
				found = 0;
				break;
			}
	}
	simthen(found);
}
