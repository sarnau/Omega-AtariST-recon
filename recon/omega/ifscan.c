/*
 * IFSCAN.C - the three scanner-state IF opcodes, at 0x1a634..0x1a740.
 *
 * Three link a6 frames and no tail gap: 0x1a632 is the addq/unlk/rts that
 * closes IF SCANNER IS LOCKED (0x1a5e0) and 0x1a740 opens IF SHIELD IS
 * DOWN, so the block is 116 + 64 + 88 = 268 bytes between them.  The
 * object's data and bss are both empty, so this module owns none of the
 * 0x3300c..0x3306f literal run and contributes nothing either way to the
 * "one file owning 0x3300c..0x3306f and text 0x1ca24..0x1ddba" bracket,
 * which starts 5.7K above this code.
 *
 * WHAT THEY ARE.  All three are entries in the 108-entry opcode table at
 * 0x32d2a that simexec.c dispatches through, and tools/opcodes.py reads
 * their statements straight out of NEW_SYN.DAT and cmdtab:
 *
 *      table slot   address    the statement the editor writes
 *          34       0x1a634    IF TANK IS BEING SCANNED THEN
 *          28       0x1a6a8    IF SCANNER IS FUNCTIONAL THEN
 *          27       0x1a6e8    IF SCANNER IS UNLOCKED THEN
 *
 * The slot for each is the long at 0x32db2, 0x32d9a and 0x32d96, and a
 * scan of the whole 0x30b90 text plus the 0x58f8 data finds each address
 * exactly once, in that table.  So all three are pure optab leaves: no
 * caller, no private helper, and nothing in the reference graph that
 * could bracket a file around them.
 *
 * Each is one simthen() call and nothing else.  simthen (0x19bcc) is
 * ifkey.c's spelling for "take the THEN branch or step simpc past it",
 * the helper 46 sites in the image share.
 *
 * THE STATE THEY READ.
 *   tr_reg[59] is OCPL's scanner lock word, scnlock.c's: the scan mode in
 *      its high nibble and the locked tank's number in its low one, zero
 *      when nothing is locked.  UNLOCKED is therefore `!tr_reg[59]'.
 *   tr_reg[4] is SCANDAMAGE, repops.c's -- REPAIR SCANNER is `repair(4)'
 *      -- and 100 is the dead threshold tnkmove.c uses on register 24.
 *   tr_part[4] is the scanner part choice, batlset.c's: it is the byte
 *      batlset() turns into the scan arc (register 3) and range
 *      (register 2), and 0 means the tank was built without a scanner.
 *      crdok.c's `if (!tnkptr[0]->tr_part[i])' is the same "no part
 *      chosen" test.
 *   tr_spcl[4] is the scan detector, one special item the way comlink.c's
 *      pair gate on tr_spcl[1] and scnlock.c's lock opcode on tr_spcl[3].
 *      Its evidence is the twin at 0x1a12c, optab slot 9, IF TANK IS NOT
 *      BEING SCANNED: it is the same 122-byte walk with the same
 *      tr_spcl[4] gate, and answers FALSE -- not TRUE -- when the item is
 *      missing.  A tank with no detector can neither learn that it is
 *      being scanned nor that it is not, which is exactly what a detector
 *      is.  (That twin is another target's ground; the name for it is not
 *      mine to coin.)
 *
 * "BEING SCANNED" is a search, not a flag.  Nothing marks the scanned
 * tank, so this opcode walks the whole roster and asks each tank what its
 * scanner is locked on: INVGet(i, 59) (0x2cdde, comlink.c's), and a hit
 * is `(lock & 15) == simcur'.  The high nibble -- the mode -- is not
 * looked at, so any lock mode counts, and a tank's own lock on itself
 * would count too.  numtank 0x38f90 is the roster length (BYTE, batlset.c
 * and comlink.c; the other name for that address, simcpu[], is the
 * 272-byte image starting there, and this is the length use).  simcur
 * 0x36f02 is the running tank's number and curtnk 0x36eea its block.
 *
 * COINED HERE, all three from the statement the editor writes, none after
 * the file, and all three distinct inside Alcyon's seven significant
 * source characters (namecheck.py: no name hazards; nothing in the 232
 * committed modules defines scanne*, scnfun* or scnunl*):
 *   scanned 0x1a634 -- IF TANK IS BEING SCANNED.
 *   scnfunc 0x1a6a8 -- IF SCANNER IS FUNCTIONAL.
 *   scnunlk 0x1a6e8 -- IF SCANNER IS UNLOCKED.  Not `unlscn', which
 *          trnface.c already defines at 0x1b7dc for the UNLOCK SCANNER
 *          opcode, and not `scnlock', which is scnlock.c's 0x1b8e8.
 * NOT coined: simthen is ifkey.c's, INVGet comlink.c's, curtnk and simcur
 * clrdest.c's and comlink.c's, numtank batlset.c's, and struct tnkrec is
 * rdbatl.c's unchanged.
 *
 * SHAPES THAT CARRY BYTES.
 *   The three-part conditions are written as ONE expression argument, not
 *   as an if/else round two simthen() calls: the original computes the
 *   whole thing into d0 with scc/tst and finishes with `and.w #1,d0' at
 *   0x1a6d6 and 0x1a72e, which is c068's value-of-a-boolean shape, and
 *   there is only one jsr per function.
 *   scnunlk's `>= 100 || !tr_part[4]' and not `!(< 100 && tr_part[4])':
 *   the original has sge at 0x1a700 and seq at 0x1a714, the operators
 *   spelled out, and it nests as (a||b)||c -- the first bne lands on the
 *   second test, not on the common tail.  tnkmove.c writes the identical
 *   pair as `curtnk->tr_reg[24] >= 100 || !curtnk->tr_part[2]'.
 *   scanned's `found' is a BYTE and needs c068 -c: with -c it is packed at
 *   -5 in a six-byte frame beside the two words, without it the compiler
 *   puts it at -6 and three displacements go wrong.  ifkey.c is the other
 *   module in this region that carries -c.
 *   `if ((lock = INVGet(i, 59)) && (lock & 15) == simcur)' -- one if with
 *   &&, and the assignment's own flags are what the beq at 0x1a666 tests;
 *   there is no reload before it.  The break is a break: it branches
 *   straight to the simthen() call at 0x1a694, past the increment.
 *   `found = -1' and not `found = TRUE': move.b #-1 is the region's idiom
 *   (scnlock.c, movshld.c) and TRUE is 1 in portab.h.
 *
 * BYTE-IDENTICAL: 268 bytes, and identical in all 268 after every one of
 * the twelve external references (three _simthen, six _curtnk, one
 * _INVGet, one _simcur, one _numtank) is resolved from the object's own
 * symbol table and relocation stream and patched in -- not merely
 * consistent with the mask.  The masked skeleton of the module occurs
 * exactly once in the 0x30b90 text, at 0x1a634, and so does each function
 * taken alone (scanned 1, scnfunc 1, scnunlk 1), so no PINNED entry is
 * needed for the module or for any single function.
 *
 * Flags: GRP26's base (c068 -s, optimize -r -x -a, as68 -j -k -q -r -m -g)
 * plus -@leaidx and -@memarra, trnface.c's and repops.c's pair, plus c068
 * -c for the packed BYTE.  Load-bearing, with the cost of dropping each:
 * c068 -s (66 words), c068 -c (3), -v (106), -C (91), -E (53), -H (47) and
 * -@leaidx (24).  -@leaidx is what puts `lea 70(a0),a0 / move.b 4(a0),d0'
 * in front of every curtnk->tr_reg[k] instead of move.w #70,d0 and an
 * indexed load, and it fires in all three functions.  Inert here and kept
 * only because the neighbouring files carry them: c168 -s -p -i -b -k -y
 * -z -q -B -F -G -S -O -R -I -@memarra, optimize -x -a, and every one of
 * as68's -j -k -q -r -m -g.  No forward branch in the module is
 * width-sensitive: dropping as68 -r changes nothing.
 */
#include "portab.h"

EXTERN VOID simthen();			/* 0x19bcc -- take the THEN branch or skip it */
EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */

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
	BYTE	tr_pad[2];		/* 68 */
	BYTE	tr_reg[98];		/* 70 -- INVGet's register file */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank now running */
EXTERN WORD simcur;			/* 0x36f02 -- its number */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in the roster */

/*
 * IF TANK IS BEING SCANNED THEN -- opcode 34.  Ask every tank on the
 * roster what its scanner is locked on, and answer TRUE when one of them
 * names us.  Needs the scan detector to ask at all.
 */
VOID scanned()
{
	WORD	i;
	WORD	lock;
	BYTE	found;

	found = 0;
	if (curtnk->tr_spcl[4])
		for (i = 0; i < numtank; i++)
			if ((lock = INVGet(i, 59)) && (lock & 15) == simcur) {
				found = -1;
				break;
			}
	simthen(found);
}

/*
 * IF SCANNER IS FUNCTIONAL THEN -- opcode 28.  A scanner was fitted and
 * its damage is still under the 100 that kills a system outright.
 */
VOID scnfunc()
{
	simthen(curtnk->tr_reg[4] < 100 && curtnk->tr_part[4]);
}

/*
 * IF SCANNER IS UNLOCKED THEN -- opcode 27.  No lock, or nothing that
 * could hold one: a dead or absent scanner reads as unlocked.
 */
VOID scnunlk()
{
	simthen(curtnk->tr_reg[4] >= 100 || !curtnk->tr_part[4]
		|| !curtnk->tr_reg[59]);
}
