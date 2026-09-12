/*
 * SCNFOR.C - four cybertank opcodes, at 0x1b2f6..0x1b366.
 *
 * Four functions, 112 bytes, four link a6 frames and no tail gap:
 * scnehq 0x1b2f6 (24), scnobj 0x1b30e (24), scnenm 0x1b326 (24) and
 * selfdst 0x1b33e (40).  0x1b366 is committed comlink.c's first function,
 * SWITCH COMMLINK OFF.
 *
 * All four are entries in optab[], the 108-entry opcode table at 0x32d2a
 * that simexec.c dispatches through, so nothing in the text calls them by
 * address and the caller scan finds nothing.  What each slot means is not
 * guesswork: NEW_SYN.DAT, which rdnsyn.c reads into nsyndat, is 109
 * big-endian offsets followed by one run of cmdtab indices per opcode, in
 * opcode order, and rendering run i with cmdtab (0x35a3c) gives the source
 * line the editor shows for opcode i.  Slot by slot:
 *
 *    13   SCAN FOR ENEMY HQ                scnehq
 *    20   SCAN FOR <the> CLOSEST OBJECT    scnobj
 *    58   SCAN FOR <the> ENEMY TANK        scnenm
 *     4   SELF DESTRUCT                    selfdst
 *
 * The three SCAN opcodes are one-line wrappers round the sweep engine at
 * 0x18e22, which takes (what to look for, last register of the answer).
 * Six call sites in the whole image, and the other three fix the shape:
 * 0x197fa passes (4, 16), 0x1982a (5, 16) and 0x19812 (6, 16), and those
 * are opcode slots 10, 36 and 37 -- DETECT OBSTRUCTION AT <n> / AT TANK
 * DIRECTION / AT SCANNER DIRECTION.  So argument one is the kind of sweep
 * (1 closest object, 2 enemy tank, 3 enemy HQ, 4 obstruction in a given
 * direction, 5 obstruction ahead, 6 obstruction along the scanner) and
 * argument two names the four-register answer block: the engine stores it
 * into tr_reg[63] and then clears tr_reg[n], [n-1], [n-2] and [n-3] at
 * 0x18e34..0x18ebe.  45 therefore clears 45/44/43/42 and 12 clears
 * 12/11/10/9, which are exactly the ENEMYHQ and ENEMY (X, Y, DIST)
 * triples committed tnkdist.c fixes plus a found/not-found word above
 * each -- the two that opcode slots 65/68 (IF ENEMY HQ WAS FOUND) and
 * 59/60 (IF ENEMY TANK WAS FOUND) test.  8 gives the CLOSEST OBJECT block
 * 8/7/6/5, which slots 63/70 test the same way.  The DETECT trio share
 * one block ending at 16 because they all answer the same question.
 *
 * The engine is also what tells the two kinds apart: for argument one
 * below 4 it clears the scanner lock tr_reg[59] and charges 8 cycles
 * (0x18e4e), and at 4 and above it charges 4 and leaves the lock alone.
 * A scan costs twice a detect.
 *
 * selfdst is the SELF DESTRUCT opcode and committed simkill.c (0x1b80e)
 * already documents it from the other end: register 61 is the tank's
 * "gone" flag, -1 means gone, and this opcode writes 1 only while the
 * register is still 0 -- a value none of the readers expects, so it is a
 * REQUEST and not a death.  simkill grants it at the end of the pass, so
 * the tank's own program finishes its turn first, and 0x1c4d2 skips any
 * tank whose 61 is non-zero so it cannot ask twice.  The guard is written
 * `if (!...)' and not `if (... == 0)': the object loads the byte into d0
 * and branches on the move (0x1b34c), where the comparison form costs an
 * ext.w and a cmp and comes out six bytes longer.
 *
 * NAMES.  The four opcode names are derived from the syntax table's own
 * wording, the way trnface.c's trnehq/trnenm are, and scn* follows
 * committed scnlock (0x1b8e8); no string attests them, so they are
 * coined.  doscan for 0x18e22 is coined too, but not freshly: committed
 * simval.c already calls 0x18e22 "the scan opcode" when it explains that
 * delrow/delcol are the relative position that opcode stores.  (Committed
 * drwstep.c calls the same address "the simulated-CPU move opcode"; that
 * is wrong -- 0x18e22 is the sweep, and the drwstep call at 0x18ff4 is
 * the step animation the sweep plays while it walks outward.  Worth a
 * one-line correction there, not made here.)  curtnk, struct tnkrec and
 * tr_reg are spelled as comlink.c, simexec.c, rdbatl.c and simkill.c
 * define them.
 *
 * BOUNDARIES.  Committed turntnk.c brackets 0x1b1e6..0x1b29c as the
 * ROTATE SCANNER family, the instruction-for-instruction twin of TURN
 * TANK; 0x1b29c and 0x1b2d0 are its two remaining members (ROTATE
 * SCANNER TO FACE ENEMY TANK, ROTATE SCANNER TO <n> <n>).  So the run
 * below this module is a family of its own, and the run above starts
 * committed comlink.c.  This module is what is left between them.
 *
 * No string literals are referenced; the module has no .data and no .bss.
 *
 * BYTE-IDENTICAL: 112 bytes, and identical in all 112 once _doscan and
 * _curtnk are resolved from the object's own symbol table and relocation
 * stream and patched in -- not merely consistent with the mask (10 of the
 * 56 words are masked).  The masked skeleton of the whole module occurs
 * exactly once in the 0x30b90 text, at 0x1b2f6, and so does each of the
 * four functions taken alone: the immediate pair each SCAN pushes is not
 * relocated, so the three 24-byte wrappers do not collide with each other
 * nor with the DETECT trio at 0x197fa/0x19812/0x1982a.  No PINNED entry
 * is needed for the module or for any function in it.
 *
 * Flags: the baseline plus -@leaidx and -@memarra, the load and store
 * halves of curtnk->tr_reg[61] -- simkill.c, clrdest.c and trnface.c need
 * the same pair for the same shape.  c068 -s, c168 -v, -C, -@leaidx and
 * -@memarra and OPT -x are load-bearing; every other flag in CGFLAGS,
 * every ASFLAGS flag and the other OPTFLAGS flags are inert here.
 */
#include "portab.h"

EXTERN VOID doscan();			/* 0x18e22 -- sweep for a thing, answer in four registers */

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

VOID scnehq()
{
	doscan(3, 45);
}

VOID scnobj()
{
	doscan(1, 8);
}

VOID scnenm()
{
	doscan(2, 12);
}

VOID selfdst()
{
	if (!curtnk->tr_reg[61])
		curtnk->tr_reg[61] = 1;
}
