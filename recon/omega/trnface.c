/*
 * TRNFACE.C - four cybertank opcodes, at 0x1b74e..0x1b80e.
 *
 * Four functions, 192 bytes, four link a6 frames and no tail gap:
 * trnehq 0x1b74e (52), trnenm 0x1b782 (52), trntoxy 0x1b7b6 (38) and
 * unlscn 0x1b7dc (50).  0x1b80e is tnkdead(), which simexec.c declares.
 *
 * All four are entries in optab[], the 108-entry opcode table at 0x32d2a
 * that simexec.c dispatches through, so nothing in the text calls them by
 * address and the caller scan finds nothing.  Their table slots are
 * 0x32d56 (11), 0x32d5a (12), 0x32d4a (8) and 0x32d8e (25).  What each
 * slot means is not guesswork: NEW_SYN.DAT, which rdnsyn.c reads into
 * nsyndat, is 109 big-endian offsets followed by one run of cmdtab
 * indices per opcode, in opcode order, and rendering run i with cmdtab
 * (0x35a3c) gives the source line the editor shows for opcode i.  Slot by
 * slot:
 *
 *     8   TURN <the> TANK TO <n> <n>          trntoxy
 *    11   TURN <the> TANK TO FACE ENEMY HQ    trnehq
 *    12   TURN <the> TANK TO FACE <the> ENEMY TANK   trnenm
 *    25   UNLOCK <the> SCANNER                unlscn
 *
 * The three TURN entries all end in the same helper at 0x1b708, which is
 * turnxy here: it works out dirto() (0x158ca) from the tank's own
 * 23/22 row and column to the square it is handed and gives the answer to
 * the chassis-turn opcode body at 0x18da0, the one tnkturn.c describes.
 * So the argument order of turnxy is (row, column), the same way round as
 * flddir.c and explode.c read 23 and 22.
 *
 * Which registers those are is settled by committed tnkdist.c: the
 * register file holds eight (X, Y, DIST) triples, of which 9/10/11 is
 * ENEMY and 42/43/44 is ENEMYHQ.  trnehq therefore reads 43 as the row
 * and 42 as the column, trnenm reads 10 and 9, and both agree with the
 * syntax table's own wording.  comlink.c reads the same two pairs when it
 * relays a sighting, which is the second, independent check.
 *
 * trntoxy takes its two operands from the p-code stream with opval()
 * (0x18392, comlink.c's name for it).  The stream order is x then y and
 * turnxy wants y first, so the first operand has to be parked: that local
 * is the whole of the link a6,#-2 frame, and writing the call as
 * turnxy(opval(), opval()) would push right to left with no local at
 * all and lose the store-and-reload at 0x1b7c0.  The sibling opcodes
 * 0x199fa (FIRE WEAPON AT <n> <n>), 0x19f72 (IF TANK FACING <n> <n>),
 * 0x1a072 (IF TANK NOT FACING <n> <n>) and 0x1b2d0 (ROTATE SCANNER TO
 * <n> <n>) are byte-for-byte the same shape over a different helper.
 *
 * unlscn drops the scanner lock: register 59 is the lock state scnlock()
 * (0x1b8e8) reads each pass and 0x1a5e0 / 0x1a6e8 test as IF SCANNER IS
 * LOCKED / UNLOCKED, and tr_spcl[3] is the scanner item, the same flag
 * the LOCK SCANNER opcode at 0x1ad14 tests before it sets 59.  tr_wait is
 * simexec.c's name for the cycle counter at offset 68; 5 is what this
 * opcode costs.
 *
 * NAMES.  No string attests any of these, so trnehq, trnenm, trntoxy,
 * unlscn and turnxy are all coined, from the syntax table's own wording.
 * unlscn is deliberately NOT scnunlk: simexec.c has already committed
 * scnlock for 0x1b8e8, which is the per-pass lock tracker and not the
 * LOCK SCANNER opcode at 0x1ad14, and a matching pair of opcode names
 * should stay clear of it.  curtnk, simcur, opval, struct tnkrec,
 * tr_spcl, tr_reg and tr_wait are spelled as comlink.c, simexec.c and
 * rdbatl.c define them.
 *
 * No string literals are referenced; the module has no .data.
 *
 * BYTE-IDENTICAL: 192 bytes, and identical in all 192 once _getval,
 * _trnfac and _curtnk are resolved from the object's own symbol table and
 * relocation stream and patched in -- not merely consistent with the
 * mask.  The masked skeleton of the whole module occurs exactly once in
 * the 0x30b90 text, at 0x1b74e, so the module needs no PINNED entry.  The
 * three TURN functions do if they are ever taken on their own: trnehq
 * alone matches 0x19842, 0x19f0a, 0x1a00a and 0x1b74e, trnenm alone
 * 0x19952, 0x19f3e, 0x1a03e, 0x1b29c and 0x1b782, and trntoxy alone
 * 0x199fa, 0x19f72, 0x1a072, 0x1b2d0 and 0x1b7b6.  unlscn alone already
 * matches only 0x1b7dc.
 *
 * Flags: the baseline plus -@leaidx and -@memarra, the load and store
 * halves of curtnk->tr_reg[k] -- clrdest.c and simexec.c need the same
 * pair for the same shape.  c068 -s, and c168 -v, -C, -@leaidx and
 * -@memarra are load-bearing; every other flag in CGFLAGS, every ASFLAGS
 * flag and every OPTFLAGS flag is inert here.
 */
#include "portab.h"

EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN VOID turnxy();			/* 0x1b708 -- swing the chassis to face a square */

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

VOID trnehq()
{
	turnxy(curtnk->tr_reg[43], curtnk->tr_reg[42]);
}

VOID trnenm()
{
	turnxy(curtnk->tr_reg[10], curtnk->tr_reg[9]);
}

VOID trntoxy()
{
	WORD	x;

	x = opval();
	turnxy(opval(), x);
}

VOID unlscn()
{
	if (curtnk->tr_spcl[3]) {
		curtnk->tr_reg[59] = 0;
		curtnk->tr_wait = 5;
	}
}
