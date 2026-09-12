/*
 * SIMKILL.C - carry out the pending self-destructs at the end of a pass over
 * the cybertanks, at 0x1b80e.
 *
 * One function, 218 bytes, one link a6 frame and no tail gap.  Its only
 * caller is 0x1c6dc, the last thing the battle stepper at 0x1c496 does
 * before it goes round again: that routine keeps a flag in -3(a6), sets it
 * at 0x1c526 whenever a tank actually got to run this pass, and calls this
 * on the way out when the flag is set.  0x1c496 and its neighbours are other
 * agents' targets this round, so any name for them is provisional; the same
 * goes for 0x1b7dc just below and 0x1b8e8 just above.
 *
 * Register 61 is the tank's "gone" flag.  tnkat.c records that -1 is the
 * only value ever written there and treats a negative 61 as a tank that is
 * no longer on its square; drwblip.c and explode.c read it the same way.
 * The opcode at 0x1b33e is the third writer and the one this function
 * answers: it puts 1 into register 61 when the register is still 0, and 1 is
 * a value none of the readers expects, so the tank is not dead yet -- it has
 * asked to die.  OCPL's keyword table holds SELF (0x361be) and DESTRUCT
 * (0x35f48) for it.  The request is granted here, at the end of the pass and
 * not inside the opcode, which is why the tank's own program gets to finish
 * its turn first; the top of 0x1c496's loop (0x1c4d2) skips any tank whose
 * 61 is non-zero, so a tank that has asked cannot run again in the meantime.
 *
 * So: walk the roster, and for every tank whose 61 is positive write the -1
 * the rest of the game understands, blow it up through explode() -- with the
 * crater flag set, the same (BYTE) -1 that function's other call site
 * passes -- and, if it was operational (register 18, endbatl.c's test),
 * book it dead.  The three lines that do the booking are the ones at
 * 0x18694..0x186c4, inside the damage path, word for word: the tank leaves
 * its side's count in tmlive[], its number goes on the end of killist[] at
 * numtank - numlive, and numlive drops.  endbatl.c reads that roll back as
 * the order of death.
 *
 * The loop counter is the simulator's own current-tank global rather than a
 * local -- the frame is link a6,#0 -- and the tank's record pointer is the
 * global cache beside it, reloaded from tnkptr[] each time round exactly as
 * 0x1c4b2 does at the top of the stepper's loop.  Both are written here and
 * read all over 0x183cc..0x1c6c4, which is the simulated CPU and nothing
 * else, and neither is named by any committed module yet.
 *
 * Names coined here, with the evidence:
 *   simkill 0x1b80e  this function.  The sim* family is simctl, simover,
 *                    simstrt, simstat, simkey.  A name built on DESTRUCT was
 *                    the alternative and is better kept for 0x1b33e, the
 *                    opcode itself.
 *   simcur 0x36f02  the tank the simulator is running.  drwstep.c and
 *                    tnkturn.c already describe it in those words, unnamed,
 *                    from their own call sites (0x18ff4 and 0x18e04); it is
 *                    distinct from curtank 0x390da, which is the tank the
 *                    display follows.  79 references, all between 0x18482
 *                    and 0x1c6c4.
 *   curtnk  0x36eea  that tank's record.  Set from tnkptr[simcur] here and
 *                    at 0x1c4b2 and read as a struct tnkrec * throughout;
 *                    330 references, all between 0x183cc and 0x1c6a0.
 * struct tnkrec is rdbatl.c's, unchanged.
 *
 * No string literals and no data of its own: the object's data and bss are
 * both empty, so this module owns none of the 0x3300c..0x3306f run.
 *
 * Flags.  The region's base set plus -U, -@leaidx, -@memarra and -W.
 *   -U  tmlive[tkteams[simcur] & 15]-- .  The destination address has to be
 *       added up, and the original does that arithmetic in a data register
 *       and moves the result across with movea.l.  Without it the module
 *       cannot be assembled at all: the address goes to an address register
 *       and the scaled index is handed the same one, giving ext.l on an
 *       address register, which as68 rejects.  -@idxadd fixes the twin of
 *       this expression on the load side (endbatl.c) and does nothing here;
 *       -@idxstore assembles but folds the subscript into the instruction,
 *       which is not the shape the image has at 0x1b898 or at 0x18694.
 *   -@leaidx  curtnk->tr_reg[61] and [18]: the member offset is a lea of its
 *       own and the subscript the displacement on top of it, which is what
 *       INVGet does at 0x2ce3c and this function at 0x1b838.
 *   -@memarra  the store side of the same member array, curtnk->tr_reg[61] =
 *       -1 at 0x1b850.  -U alone works the address out in a data register
 *       there too; the original leas it, and -@memarr does not reach it
 *       because -U has already asked for a data register.
 *   -W  the (BYTE) -1 handed to explode(), which is ext.w'd at 0x1b85e --
 *       explode.c carries the same flag for the same construct.
 * Dropping any of the four changes the bytes.  Of the base set -p, -v, -b,
 * -h, -C and -E are load-bearing here and the rest are inert; CFLAGS -s is
 * load-bearing; every ASFLAGS and OPTFLAGS flag is inert.
 */
#include "portab.h"

EXTERN VOID explode();			/* 0x213ca */

/*
 * The cybertank record, 170 bytes, as rdbatl.c has it: INVGet (0x2cdde)
 * reads register n as tr_reg[n], so the register file is at offset 70.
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

EXTERN struct tnkrec *tnkptr[];		/* 0x39230, each tank's block */
EXTERN struct tnkrec *curtnk;		/* 0x36eea, the running tank's block */
EXTERN WORD simcur;			/* 0x36f02, the tank the simulator runs */
EXTERN WORD tmlive[];			/* 0x392ac, live tanks per side */
EXTERN WORD numlive;			/* 0x392b2, live tanks in all */
EXTERN BYTE killist[];			/* 0x36eee, the dead in the order they died */
EXTERN BYTE numtank;			/* 0x38f90, entries in the roster */
EXTERN BYTE tkteams[];			/* 0x3901b, team and place, a nibble each */

VOID simkill()
{
	for (simcur = 0; simcur < numtank; simcur++) {
		curtnk = tnkptr[simcur];
		if (curtnk->tr_reg[61] > 0) {
			curtnk->tr_reg[61] = -1;
			explode(simcur, (BYTE) -1);
			if (curtnk->tr_reg[18]) {
				tmlive[tkteams[simcur] & 15]--;
				killist[numtank - numlive] = simcur;
				numlive--;
			}
		}
	}
}
