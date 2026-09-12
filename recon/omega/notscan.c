/*
 * NOTSCAN.C - three negated cybertank IF opcodes, at 0x1a0da..0x1a1a6.
 *
 * Three link a6 frames and no tail gap: 0x1a0d8 is the rts that closes IF
 * REPAIR KIT IS UNAVAILABLE (0x1a0b4) and 0x1a1a6 is the link that opens
 * IF SCANNER IS NOT FUNCTIONAL, so the block is 44 + 38 + 122 = 204 bytes
 * between them.  The object's data and bss are both empty, so this module
 * owns none of the 0x3300c..0x3306f literal run and says nothing either
 * way about the "one file owning 0x3300c..0x3306f and text 0x1ca24..
 * 0x1ddba" bracket -- this code sits 10K below where that bracket starts.
 *
 * WHAT THEY ARE.  All three are entries in the 108-entry opcode table at
 * 0x32d2a that simexec.c dispatches through, and tools/opcodes.py reads
 * their statements straight out of NEW_SYN.DAT and cmdtab:
 *
 *      table slot   address    the statement the editor writes
 *          40       0x1a0da    IF MOVEMENT IS NOT OBSTRUCTED THEN
 *          46       0x1a106    IF REMOTE SCANNER IS UNAVAILABLE THEN
 *           9       0x1a12c    IF TANK IS NOT BEING SCANNED THEN
 *
 * The slot for each is the long at 0x32dca, 0x32de2 and 0x32d4e, and a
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
 *   tr_reg[15] is OBSTACLEDIST, the distance DETECT OBSTRUCTION leaves
 *      behind (registers 13/14/15/16 are the OBSTACLE quad).  "Movement
 *      is obstructed" is distance exactly 1 -- the obstacle in the next
 *      cell -- so the negated test is `!= 1' and not `> 1': a cleared
 *      register reads 0 and answers "not obstructed", which is what the
 *      positive twin at 0x1a592 (slot 39) computes with seq over the very
 *      same cmp.w #1.
 *   tr_reg[38] is REMOTESLEFT, the count of remote scanners still
 *      carried.  launscn.c states the pair from the other side: "the two
 *      opcodes that ask about it read exactly that byte and nothing else
 *      -- 0x1a5be (IF REMOTE SCANNER IS AVAILABLE) pushes
 *      curtnk->tr_reg[38] to simthen and 0x1a106 (IF REMOTE SCANNER IS
 *      UNAVAILABLE) pushes seq of it", and 0x1aa02 is the opcode that
 *      spends one.
 *   tr_spcl[4] is the Listener, the scan detector -- ifscan.c's
 *      identification, and this function is the evidence ifscan.c cites
 *      for it: without the item the answer is FALSE here just as it is
 *      FALSE in the positive twin, so a tank with no detector can learn
 *      neither that it is being scanned nor that it is not.
 *
 * "BEING SCANNED" is a search, not a flag: nothing marks the scanned
 * tank, so notscan walks the roster and asks each tank what its scanner
 * is locked on -- INVGet(i, 59) (0x2cdde, comlink.c's) -- and a hit is
 * `(lock & 15) == simcur'.  This is the same 122-byte walk as ifscan.c's
 * scanned() at 0x1a634 with the two stores swapped: found starts at -1
 * inside the gate and is cleared by the first hit, where scanned() starts
 * at 0 and sets -1.  numtank 0x38f90 is the roster length (BYTE,
 * batlset.c and comlink.c; simcpu[] is the other name for that address,
 * the 272-byte image starting there, and this is the length use).
 * simcur 0x36f02 is the running tank's number and curtnk 0x36eea its
 * block.
 *
 * COINED HERE, all three from the statement the editor writes, none after
 * the file, all three distinct inside Alcyon's seven significant source
 * characters, and namecheck.py reports no name hazards (nothing among the
 * 461 functions in the 232 committed modules defines notobs*, remuna* or
 * notsca*):
 *   notobst 0x1a0da -- IF MOVEMENT IS NOT OBSTRUCTED.
 *   remunav 0x1a106 -- IF REMOTE SCANNER IS UNAVAILABLE.  Not `launscn',
 *          which is 0x1aa02's, and not `remscn', which would not say
 *          which of the pair it is.
 *   notscan 0x1a12c -- IF TANK IS NOT BEING SCANNED, against committed
 *          ifscan.c's `scanned' 0x1a634 for the positive.  Distinct from
 *          scnfunc, scnunlk (ifscan.c), scnlock (scnlock.c), unlscn
 *          (trnface.c), lokscan, launscn and jamscan.
 * The positive twins of the first two, 0x1a592 and 0x1a5be, are another
 * target's ground this round and the names for them are not mine.
 * NOT coined: simthen is ifkey.c's, INVGet comlink.c's, curtnk and simcur
 * clrdest.c's and comlink.c's, numtank batlset.c's, and struct tnkrec is
 * rdbatl.c's unchanged.
 *
 * SHAPES THAT CARRY BYTES.
 *   remunav is `== 0' and NOT `!': the original applies seq straight to
 *   the move.b's own flags, where `!curtnk->tr_reg[38]' promotes first
 *   and gives ext.w / seq / tst.b / and -- four bytes too many, and the
 *   only residual the first build had.  (`-@notcc' adds a second tst.b
 *   and does not help; it is inert on the source as written.)  notobst,
 *   by contrast, is a written relational and does carry the ext.w.
 *   The tr_spcl[4] gate is an if/else with the `!' on the condition, not
 *   a pre-set followed by a bare if: the original tests the byte FIRST
 *   and clr's found in the fall-through arm (0x1a13e bne / 0x1a140 clr.b
 *   / 0x1a144 bra), where ifscan.c's positive twin clears found before
 *   the test and needs no bra.  `if (x == 0)' would tst in place; `if
 *   (!x)' loads into d0 and branches, which is the move.b at 0x1a13a.
 *   `found' is a BYTE and needs c068 -c: with -c it is packed at -5 in a
 *   six-byte frame beside the two words, without it four words go wrong.
 *   ifscan.c and ifkey.c are the other modules in this region carrying -c.
 *   `if ((lock = INVGet(i, 59)) && (lock & 15) == simcur)' -- one if with
 *   &&, and the assignment's own flags are what the beq at 0x1a166 tests;
 *   there is no reload before it.  The break is a break: it branches
 *   straight to the simthen() call at 0x1a192, past the increment.
 *   `found = -1' and not `found = TRUE': move.b #-1 is the region's idiom
 *   (scnlock.c, movshld.c, ifscan.c) and TRUE is 1 in portab.h.
 *
 * CROSS-CHECK against the IBM port (Omega_Python/omega_sim), which agrees
 * on two of three and is wrong on the third.  Its OPCODE_DISASSEMBLY.md
 * gives slot 39 as `OBSTACLEDIST == 1' and slot 40 as `OBSTACLEDIST != 1'
 * at these very addresses, matching the bytes exactly.  Its remote-
 * scanner pair is `REMOTESLEFT > 0' / `<= 0' where the ST tests `== 0' on
 * a count that is never negative -- same answer, different spelling.  But
 * its op_if_not_being_scanned is `not _is_being_scanned(...)', which
 * answers TRUE for a tank with no Listener where these bytes answer
 * FALSE; that is a second recorded instance of the port disagreeing with
 * the ST binary, after its op_lock_scanner mode numbers.
 *
 * BOUNDARIES.  Nothing here fixes one.  All three are optab leaves with
 * no reference outside the table, both edges are rts/link with no tail
 * gap, and the object has no data to place.  The statement order is the
 * editor's menu order, not the alphabet: in the positive block these
 * three are slots 39 (0x1a592), 45 (0x1a5be) and 34 (0x1a634), in that
 * address order, and the one positive that falls between 45 and 34 --
 * slot 26, IF SCANNER IS LOCKED at 0x1a5e0 -- is one of the entries with
 * no negated form.  So the negative run is an order-preserving
 * subsequence of the positive run across the whole of this target, which
 * is exactly what shlddwn.c predicted and means no break inside either
 * block is evidence of a file boundary.  The natural larger unit is the
 * whole negated-IF run 0x1a00a..0x1a268; the concatenation test is the
 * parent's.  One datum for it: this module builds byte-identical with
 * -@notcc added (shlddwn.c's flag) and with -@memarra dropped, so its
 * flag set is compatible with both of the neighbouring positive files.
 *
 * BYTE-IDENTICAL: 204 bytes, and identical in all 204 after every one of
 * the nine external references (three _simthen, three _curtnk, one
 * _INVGet, one _simcur, one _numtank -- resolved from the object's own
 * symbol table and type-5/type-4 relocation pairs and patched in) -- not
 * merely consistent with the mask.  The masked skeleton of the module
 * occurs exactly once in the 0x30b90 text, at 0x1a0da, and so does each
 * function taken alone (notobst 1 at 0x1a0da, remunav 1 at 0x1a106,
 * notscan 1 at 0x1a12c), so no PINNED entry is needed for the module or
 * for any single function.
 *
 * Flags: GRP26's base (c068 -s, optimize -r -x -a, as68 -j -k -q -r -m
 * -g) plus -@leaidx and -@memarra, ifscan.c's and ifrange.c's pair, plus
 * c068 -c for the packed BYTE -- i.e. ifscan.c's line unchanged.
 * Load-bearing, with the cost in mismatching words of dropping each:
 * c068 -s (67), c068 -c (4), c168 -v (82), -C (75), -E (76) and -@leaidx
 * (12).  -@leaidx is what puts `lea 70(a0),a0 / move.b k(a0),d0' in front
 * of every curtnk->tr_reg[k] instead of move.w #70,d0 and an indexed
 * load, and it fires in all three functions.  Inert here and kept only
 * because the neighbouring files carry them: c168 -s -p -i -b -k -y -z -h
 * -q -B -F -G -H -S -O -R -I -@memarra, optimize -x -a, and every one of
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
