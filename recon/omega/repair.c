/*
 * REPAIR.C - spend one repair kit on one damage register, at 0x1b06a.
 *
 * One function, 174 bytes, one link a6,#-2 frame and no tail gap: 0x1b068
 * is the rts of the function above and 0x1b06a is a link, 0x1b116 is this
 * one's rts and 0x1b118 opens the next.  The object carries no data and no
 * bss, so this module owns none of the 0x3300c..0x3306f literal run.
 *
 * Not an optab entry -- tools/opcodes.py does not list 0x1b06a -- but all
 * five of its references are, and they are consecutive:
 *
 *   0x1b118  REPAIR ARMOR      calls repair(25)
 *   0x1b12c  REPAIR INTERNAL   calls repair(17)
 *   0x1b140  REPAIR SCANNER    calls repair(4)
 *   0x1b154  REPAIR TREADS     calls repair(24)
 *   0x1b168  REPAIR WEAPON     calls repair(28)
 *
 * Each is a six-instruction wrapper that pushes one constant and calls
 * here, and nothing else in the 0x30b90 text refers to 0x1b06a.  So this
 * is the REPAIR family's private helper and belongs in whatever file owns
 * 0x1b118; it is defined above its five callers, so no forward declaration
 * is needed if the two are concatenated.  The five wrappers themselves are
 * in text order ARMOR, INTERNAL, SCANNER, TREADS, WEAPON -- alphabetical,
 * not opcode order (82, 81, 84, 83, 85), which is how the source was
 * written and not how NEW_SYN.DAT numbers them.
 *
 * The name `repair' is coined here.  The binary's own NEW_SYN.DAT names
 * the five statements REPAIR <part>, and the constants 25, 17, 4, 24 and
 * 28 are exactly the five damage registers: ARMORDAMAGE, INTDAMAGE, the
 * scanner's, TREADDAMAGE and WEAPDAMAGE, as the Python port's variable
 * table (Omega_Python/omega_sim/config.py 0x11 INTDAMAGE, 0x18
 * TREADDAMAGE, 0x19 ARMORDAMAGE, 0x1c WEAPDAMAGE) has them.  Register 37
 * is 0x25 KITSLEFT in the same table, and the Repair Kit is special item
 * 2 there.  So the parameter is a damage register and the routine is the
 * repair itself.  7 source characters, no truncation.
 *
 * What it does: nothing at all unless a kit is left.  A kit is spent up
 * front -- the decrement happens before the second test, so calling
 * REPAIR on an undamaged part burns a kit for nothing.  That is the
 * original's own order, not a reconstruction artefact: the store to
 * tr_reg[37] at 0x1b096 is ahead of the load of tr_reg[reg] at 0x1b0a8.
 * A damaged part then loses rand(16) + rand(16) + 5 points of damage,
 * floored at 0 by max() -- so 5 to 35, averaging 20 -- and the tank is
 * charged 60 cycles in tr_wait plus two usefuel() calls, the same pair
 * tnkmove() pays for a square of movement.
 *
 * struct tnkrec is rdbatl.c's, unchanged; tr_wait at 68 and tr_reg at 70
 * are tnkmove.c's names.  curtnk 0x36eea is clrpath/clrdest/simkill's,
 * rand 0x15972 is fldrnd.c's, usefuel 0x185b4 is simexec.c's and max
 * 0x30824 is vwleft.c's.  Nothing here is coined but the function name.
 *
 * `if (n = curtnk->tr_reg[37])' and not `n = ...; if (n)': the object
 * branches on the flags the move into -2(a6) leaves, with no reload, at
 * 0x1b07e/0x1b082 and again at 0x1b0ae/0x1b0b2.  The two tests nest into
 * one exit, which is why both beq go to the same 0x1b114 -- the outer one
 * as beq.w, its displacement being 144.
 *
 * BYTE-IDENTICAL: 174 bytes, and identical in all 174 after every one of
 * the ten relocations is resolved from the object's own symbol table and
 * relocation stream and the real addresses patched in -- not merely
 * consistent with the mask.  The masked skeleton occurs exactly once in
 * the 0x30b90 text, at 0x1b06a, so no PINNED entry is needed.
 *
 * Flags: the region's base (c068 -s, as68 -j -k -q -r -m -g, optimize
 * -r -x -a) plus -@leaidx and -@memarra, clrdest.c's and simkill.c's pair
 * for curtnk->tr_reg[k], plus two flags that already exist in the corpus:
 *   -@idxchar   simid.o's.  The store curtnk->tr_reg[reg] = ... with a
 *               variable subscript: it puts the index in a data register
 *               and emits move.b d0,0(a0,d1.w) at 0x1b0f8.  Without it
 *               c168 builds the address into a0 and emits ext.l a0 /
 *               add.l a0,a0, which as68 rejects outright -- the same
 *               failure the Makefile's batlset.o note records.
 *   -@bopvh     prnt.o's, ctrtext.o's, tnkdist.o's and butcatwd.o's.
 *               n - rand(16) - rand(16): both operands hard, so the call
 *               result goes to d1 and the running value spills as a long
 *               (0x1b0c0, 0x1b0c8, 0x1b0d6, 0x1b0d8).  Without it c168
 *               pushes both rand results as words and pops them into the
 *               subtractions, 4 words shorter.  -X gets only the second
 *               half of the shape.
 * Drop-one: -C (56 words), -B (3), -@leaidx (4), -@memarra (50),
 * -@idxchar (as68 error), -@bopvh (32) and c068 -s all break the module.
 * -p -v -i -b -k -y -z -h -q -E -F -G -H -S -O -R -I are inert here, and
 * so is every one of ASFLAGS and OPTFLAGS -- including as68 -r, which has
 * no branch left to shorten.
 */
#include "portab.h"

EXTERN WORD rand();			/* 0x15972 -- 0..n-1 */
EXTERN VOID usefuel();			/* 0x185b4 -- three off the tank's clock */
EXTERN WORD max();			/* 0x30824 */

/* The cybertank record, as rdbatl.c, tnkmove.c and simexec.c have it. */
struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_wait;		/* 68 -- cycles still owed for this opcode */
	BYTE	tr_depth;		/* 69 */
	BYTE	tr_reg[98];		/* 70 -- the OCPL variables */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank now running */

VOID repair(reg)
WORD reg;
{
	WORD	n;

	if (n = curtnk->tr_reg[37]) {
		curtnk->tr_reg[37] = n - 1;
		if (n = curtnk->tr_reg[reg]) {
			curtnk->tr_reg[reg] = max(0, n - rand(16) - rand(16) - 5);
			curtnk->tr_wait = 60;
			usefuel();
			usefuel();
		}
	}
}
