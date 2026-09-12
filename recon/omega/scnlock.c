/*
 * SCNLOCK.C - track the square a locked-on scanner is following, at 0x1b8e8.
 *
 * One function, 478 bytes, one link a6 frame and no tail gap.  Its only
 * caller is 0x1c670, inside the battle stepper's per-tank pass: that code
 * runs a tank only when register 18 is set, and reaches this routine when
 * register 4 is under 100 and register 3 is non-zero -- the scanner is not
 * destroyed and has an arc -- taking the result into a flag it then ORs
 * with the mover at 0x1bb32 and, if either moved something, finishing with
 * tnkdist() (0x1bfee) to recompute the scan distances.  So this is the
 * scanner half of one pass, and it runs before the distances are redone.
 *
 * Register 59 is OCPL's lock word and the opcode at 0x1ad20 is what writes
 * it.  That opcode gates on tr_spcl[3] -- one special item, the way
 * comlink.c's pair gate on tr_spcl[1] -- switches on register 63, takes
 * register 8 for case 1 and register 12 for case 2, and writes back
 * (value & 15) | 0x10 or | 0x20 when the value's bit 7 is set, or
 * value | 0x80 when it is not.  Registers 8 and 12 are the two "what did
 * the scanner find" type variables, and bit 7 there marks a tank with its
 * number in the low nibble; the CCL keyword table has LOCK (0x3607e),
 * LOCKED (0x36084), UNLOCK (0x3624a) and UNLOCKED (0x36252), and the
 * status line has "Scanner Lock" at 0x317a2.
 *
 * So register 59 carries the scan mode in its high nibble and the locked
 * tank in its low one, and this routine re-reads that tank every pass:
 *
 *   nothing locked      -- return 0, quietly.  This is the common case and
 *                          the one that must not cost the tank anything.
 *   bit 7 set           -- the lock was taken on something that is not a
 *                          tank, so there is nothing to follow.
 *   the slot went empty
 *   or the tank is dead
 *   or the sight line is blocked
 *                       -- the lock is broken: 0x1b7dc clears register 59
 *                          and charges the 5 cycles.
 *   otherwise           -- copy the tank's square into the slot's own x/y
 *                          pair and point the scanner head at it.
 *
 * The registers this touches, and how each is fixed.  22 is the column and
 * 23 the row -- drwblip.c, tnkat.c and tnkcur.c all read that pair through
 * INVGet and clrdest.c says the same of curtnk->tr_reg[].  61 is the "gone"
 * flag, as tnkat.c, drwblip.c and simkill.c have it.  8 and 12 are the type
 * variables above, and 5/6 and 9/10 the x/y that go with them -- the code
 * writes slot-3 and slot-2, three and two below the type, which is the same
 * offset either way.  1 is the scanner's own heading: it is the one register
 * this routine writes that is not part of a found-object record, and
 * calcdir() returns a compass direction 0..7.  Every one of these agrees
 * with the variable table the Python port carries for the IBM build
 * (Omega_Python/omega_sim/config.py: 0x01 SCANDIR, 0x05 OBJX, 0x06 OBJY,
 * 0x08 OBJTYPE, 0x09 ENEMYX, 0x0a ENEMYY, 0x0c ENEMYTYPE, 0x16 TANKX,
 * 0x17 TANKY, 0x3b LOCKEDSTATE, 0x3d ISDEAD), which independently matches
 * this binary at 20, 21, 22, 23, 59, 60 and 61.
 *
 * The switch is a switch and not an if: one cmpi.w #2 and a jmp to the
 * default, which is c068 -j's shape for a source `default', and two branches
 * after the default body where an unbraced fall-out would leave one.  Only
 * case 2 is named because only mode 2 differs; mode 1 arrives at the
 * default.  delrow/delcol (simctl.c's, 0x392b4/0x392b6) are updated only for
 * the tank the display is following, which is curtank 0x390da and not
 * simcur 0x36f02 -- the two are compared here, and picktnk() zeroes the same
 * pair when the followed tank changes.
 *
 * Names coined here, all provisional where they name something outside this
 * module -- 0x1b7dc, 0x1b80e and 0x1bac6 are other agents' ground this round:
 *   scnlock 0x1b8e8  this function.  Nothing in the image names it; the
 *                    binary's own "Scanner Lock" is the phrase it implements.
 *   unlscn 0x1b7dc  drop the lock.  50 bytes just below 0x1b80e, called from
 *                    0x1ba50, 0x1ba5e and 0x1ba6c and from nowhere else in the
 *                    text -- three call sites, all three inside this function,
 *                    so it is called only from here -- though it is ALSO optab slot 25, UNLOCK
 *                    SCANNER, which trnface.c reconstructs under that name; it belongs to
 *                    whichever file owns 0x1b7dc.  It is `if (tr_spcl[3])
 *                    { tr_reg[59] = 0; tr_pad[0] = 5; }', the same special-item
 *                    gate the lock opcode opens with.  clrdest.c's clr-prefix.
 *   cansee  0x18b90  clear line of sight between two squares: it steps from
 *                    the first square toward the second through 0x18a36,
 *                    fails on a field byte (0x39f0e) with bit 7 set or whose
 *                    class in the table at 0x32f1e is 4 or more, and returns
 *                    (BYTE) -1 when it arrives.  Called from 0x191da, 0x192cc
 *                    and 0x1b9ca.
 * calcdir 0x18ca6 is comlink.c's spelling, and curtnk 0x36eea and simcur
 * 0x36f02 are simkill.c's and clrdest.c's; INVGet, curtank, delrow and delcol
 * come from drwblip.c and simctl.c.  struct tnkrec is rdbatl.c's, unchanged.
 *
 * (BYTE) -1 for true is this region's idiom, not a cast I chose: the object
 * has move.b #-1,d0 against move.w #0,d0 for the false returns, and 0x18b90
 * two blocks away returns the same two ways.  simctl.c passes (BYTE) -1 to
 * seltank for the same reason.
 *
 * No string literals and no data of its own: the object's data and bss are
 * both empty, so this module owns none of the 0x3300c..0x3306f run.
 *
 * BYTE-IDENTICAL: 478 bytes, and identical in all 478 after every one of the
 * nine externals is resolved from the object's own symbol table and
 * relocation stream and patched in -- not merely consistent with the mask.
 * The masked skeleton occurs exactly once in the 0x30b90 text, at 0x1b8e8,
 * so no PINNED entry is needed.
 *
 * Flags: GRP24's base (c068 -s, optimize -r -x -a, as68 -j -k -q -r -m -g)
 * plus -@leaidx and -@memarra, which clrdest.c and simkill.c already carry
 * for curtnk->tr_reg[k], plus:
 *   c068 -j and as68 -x   the switch.  -j reaches the source default by jmp;
 *                         -x then refuses to shorten the two forward branches
 *                         that span that jmp's label, which is what leaves
 *                         bra.w at 0x1b926 and 0x1b930 beside bra.s at
 *                         0x1b93a and 0x1b93c.  Dropping -j costs 161 words,
 *                         dropping -x 160.
 *   -P and -@scrind       delrow/delcol: move.b 23(a0),d3 / ext.w d3 /
 *                         sub.w d3,d0 at 0x1ba22 and 0x1ba3e.  -@scrind is
 *                         new -- see the report; it is -P's rule for a member
 *                         byte reached through a pointer, which -P's own row
 *                         only reaches when the operand is already
 *                         addressable.  Either flag alone leaves 6 words.
 * Inert here and kept only because the region shares them: -i -k -y -z -h -q
 * -E -F -G -H -S -O -I, as68 -j -k -m -g, optimize -a.
 */
#include "portab.h"

EXTERN VOID unlscn();			/* 0x1b7dc -- drop the lock, charge 5 cycles */
EXTERN BOOLEAN cansee();		/* 0x18b90 -- clear sight line, square to square */
EXTERN WORD calcdir();			/* 0x18ca6 -- compass direction, square to square */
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
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN WORD delrow;			/* 0x392b4 -- how far the view has to scroll */
EXTERN WORD delcol;			/* 0x392b6 */

BOOLEAN scnlock()
{
	WORD	slot;			/* the found-object type register, 8 or 12 */
	WORD	lock;			/* register 59: mode in bits 4-7, tank in 0-3 */
	WORD	tank;			/* the tank the scanner is locked on */
	WORD	x;			/* and its square */
	WORD	y;

	lock = curtnk->tr_reg[59];
	if (lock) {
		if (!(lock & 0x80)) {
			tank = lock & 15;
			switch (lock >> 4) {
			case 2:
				slot = 12;
				break;
			default:
				slot = 8;
				break;
			}
			if (curtnk->tr_reg[slot] && !INVGet(tank, 61)) {
				x = INVGet(tank, 22);
				y = INVGet(tank, 23);
				if (cansee(curtnk->tr_reg[23], curtnk->tr_reg[22], y, x)) {
					curtnk->tr_reg[slot - 3] = x;
					curtnk->tr_reg[slot - 2] = y;
					if (simcur == curtank) {
						delrow = y - curtnk->tr_reg[23];
						delcol = x - curtnk->tr_reg[22];
					}
				} else {
					unlscn();
					return (0);
				}
			} else {
				unlscn();
				return (0);
			}
		} else {
			unlscn();
			return (0);
		}
		curtnk->tr_reg[1] = calcdir(curtnk->tr_reg[23], curtnk->tr_reg[22],
					    y, x);
		return ((BYTE) -1);
	}
	return (0);
}
