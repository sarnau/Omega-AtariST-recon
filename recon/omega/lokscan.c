/*
 * LOKSCAN.C - the LOCK SCANNER opcode, at 0x1ad14..0x1ae46.
 *
 * One function, 306 bytes, one link a6,#-2 frame and no tail gap: 0x1ad12
 * is the rts that closes the function above and 0x1ad14 is a link; 0x1ae44
 * is this one's rts and 0x1ae46 opens committed lowshld.c.
 *
 * It is optab slot 24.  tools/opcodes.py renders NEW_SYN.DAT through cmdtab
 * and gives that slot the editor statement LOCK <the> SCANNER, so the name
 * comes from the statement the way turntnk.c, trnface.c, movtank.c and
 * lowshld.c take theirs.  `lokscan' is coined: `scnlock' is already
 * committed for the per-pass lock tracker at 0x1b8e8 and `unlscn' for the
 * UNLOCK SCANNER opcode at 0x1b7dc (trnface.c slot 25), and trnface.c says
 * in so many words that the opcode pair should stay clear of scnlock.  So
 * this is unlscn's mate.  7 source characters, no truncation.  Its only
 * reference in the whole image is the optab entry at 0x32d8a -- the four
 * bytes 0001ad14 occur exactly once in text and data together -- which is
 * what every optab leaf looks like.
 *
 * What it does.  usefuel() (0x185b4) burns the unit of fuel first, before
 * any test, exactly as lowshld and raishld do.  Then three gates, all three
 * branching to the one exit, which is why the && chain and not nested ifs:
 * tr_spcl[3] is the scanner-lock item -- the same flag unlscn tests before
 * it clears 59, and trnface.c already identifies it -- and registers 4 and
 * 28 are the scanner's and the weapon's damage, 100 meaning destroyed.
 * (The Python port's variable table, Omega_Python/omega_sim/config.py, has
 * 0x04 SCANDAMAGE, 0x1C WEAPDAMAGE, 0x08 OBJTYPE, 0x0C ENEMYTYPE, 0x3B
 * LOCKEDSTATE and 0x3F SCANMODE, and its own op_lock_scanner carries the
 * same three gates in the same order over the same six registers.  That the
 * weapon has to be alive to lock the scanner is the original's rule, not a
 * misread: the load at 0x1ad52 is 28 off tr_reg and the compare is 100.)
 *
 * Register 63 is the scan mode -- which kind of sweep was last run -- and
 * LOCK has no operand of its own, so it piggybacks on that: mode 1 locks
 * onto the closest-object slot (register 8) and mode 2 onto the enemy-tank
 * slot (register 12); every other mode, including the obstruction scans,
 * falls to the default and locks nothing.  An empty slot locks nothing
 * either.  What is written into register 59 is the type byte requalified:
 * with bit 7 set -- scnlock.c's "a tank, with its number in the low nibble"
 * -- the number is kept and tagged 0x10 for an object lock or 0x20 for an
 * enemy lock, and with bit 7 clear the whole value is tagged 0x80 instead.
 * scnlock() (0x1b8e8) then re-reads 59 every pass, follows the tank in the
 * low nibble, and drops the lock the moment it cannot see it.  The opcode
 * costs 5 cycles in tr_wait, the same 5 unlscn charges.
 *
 * The switch is a switch and not an if chain: one bra to a compare chain in
 * ascending case value at 0x1ae10 and a jmp to the default at 0x1ae1e,
 * which is c068 -j's shape for a source `default'.  The default body is a
 * bare `return' and is followed by the fall-out bra to the break label that
 * the last case in source order always gets.
 *
 * The braces around each `return' are load-bearing.  Written unbraced as
 * `if (lock == 0) return; else ...' c168 folds the two into one inverted
 * branch and the module comes out 298 bytes; the original has the braced
 * shape -- bne.s over a bra.w to the exit, then the bra.s over the else --
 * at 0x1ad8c and again at 0x1add4.
 *
 * struct tnkrec is rdbatl.c's, unchanged; tr_spcl, tr_reg and tr_wait are
 * spelled as comlink.c, repair.c and lowshld.c define them, curtnk 0x36eea
 * as clrdest.c and simkill.c do, and usefuel 0x185b4 as simexec.c and
 * movtank.c declare it -- taking no arguments.  Nothing here is coined but
 * the function name.
 *
 * No string literals; the object's data and bss are both empty, so this
 * module owns none of the 0x3300c..0x3306f literal run.
 *
 * BYTE-IDENTICAL: 306 bytes, and identical in all 306 after every one of
 * the ten relocations is resolved from the object's own symbol table and
 * relocation stream and the real addresses patched in -- not merely
 * consistent with the mask.  The masked skeleton occurs exactly once in the
 * 0x30b90 text, at 0x1ad14, so no PINNED entry is needed.
 *
 * Flags: the region's base (c068 -s, optimize -r -x -a, as68 -j -k -q -r -m
 * -g) plus -@leaidx and -@memarra, clrdest.c's and lowshld.c's load/store
 * pair for curtnk->tr_reg[k], plus:
 *   c068 -j and as68 -x   the switch, exactly as scnlock.c has it.  -j
 *                         reaches the source default by jmp; -x then
 *                         refuses to shorten the five forward branches that
 *                         span that jmp's label at 0x1ae0c, which is what
 *                         leaves bra.w at 0x1ad8e, 0x1adbc, 0x1adda and
 *                         0x1ae08 beside bra.s at 0x1ad92 and 0x1ae0e.
 *                         Dropping -j costs 10 bytes, dropping -x 6.
 * Drop-one: c068 -s (1 word), c068 -j, as68 -x, c168 -v (125 words), -C
 * (111), -B (3), -E (114), -@leaidx (24) and -@memarra (16) all break the
 * module.  -p, -i, -b, -k, -y, -z, -h, -q, -F, -G, -H, -S, -O, -R, -I are
 * inert here, and so is every remaining ASFLAGS flag -- including as68 -r,
 * which has no branch left to shorten -- and all of OPTFLAGS.
 */
#include "portab.h"

EXTERN VOID usefuel();			/* 0x185b4 -- burn one unit of fuel */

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
 * LOCK <the> SCANNER -- opcode 24.
 */
VOID lokscan()
{
	WORD	lock;			/* register 59's new value */

	usefuel();
	if (curtnk->tr_spcl[3] && curtnk->tr_reg[4] != 100
	    && curtnk->tr_reg[28] != 100) {
		switch (curtnk->tr_reg[63]) {
		case 1:
			lock = curtnk->tr_reg[8];
			if (lock == 0) {
				return;
			} else if (lock & 0x80)
				lock = (lock & 15) | 0x10;
			else
				lock = lock | 0x80;
			break;
		case 2:
			lock = curtnk->tr_reg[12];
			if (lock == 0) {
				return;
			} else if (lock & 0x80)
				lock = (lock & 15) | 0x20;
			else
				lock = lock | 0x80;
			break;
		default:
			return;
		}
		curtnk->tr_reg[59] = lock;
		curtnk->tr_wait = 5;
	}
}
