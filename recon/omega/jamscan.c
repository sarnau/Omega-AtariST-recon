/*
 * JAMSCAN.C - the JAM SCANNER SIGNAL opcode, at 0x1a982.
 *
 * One function, 128 bytes, one link a6,#-2 frame and no tail gap: 0x1a980
 * is the rts of the function above (IF WEAPON IS FUNCTIONAL, 0x1a956) and
 * 0x1a982 is a link; 0x1aa00 is this one's rts and 0x1aa02 opens the next
 * (LAUNCH REMOTE SCANNER -- another agent's target this round, so treat
 * any name for it as provisional).  The object carries no data and no bss,
 * so this module owns none of the 0x3300c..0x3306f literal run.
 *
 * An optab leaf.  The only reference to 0x1a982 anywhere in the image is
 * the long at data+0x221e = 0x32dae, which is 0x32d2a + 33*4 -- optab slot
 * 33 -- and nothing in the 0x30b90 text calls it.  tools/opcodes.py reads
 * slot 33 out of NEW_SYN.DAT as `JAM ?ab SCANNER ?ab SIGNAL', so the name
 * jamscan is derived from the game's own statement, not invented; 7 source
 * characters, no truncation, and no other corpus symbol starts jamsca.
 *
 * What it does.  It is gated on tr_spcl[5], and the Python port's table
 * (Omega_Python/omega_sim/config.py SPECIAL_JAMMER = 5) names special item
 * 5 the Jammer -- the same gate-on-one-special-item shape comlink.c has on
 * tr_spcl[1] (CommLink) and scnlock.c on tr_spcl[3] (Scanner Lock).  With
 * the Jammer fitted, it walks the whole roster and, for every tank whose
 * register 59 has this tank's number in its low nibble, writes 0 over that
 * register: register 59 is the OCPL lock word, mode in bits 4-7 and the
 * locked tank in bits 0-3 (scnlock.c), so this breaks every scanner lock
 * that was taken on us.  It then clears its own register 59 -- the jammer
 * drops its own lock too -- and charges 8 cycles in tr_wait.
 *
 * usefuel() is paid unconditionally, ahead of the special-item test, so a
 * tank without a Jammer still burns the fuel for the statement.  That is
 * the original's order and not a reconstruction artefact: the jsr at
 * 0x1a986 is the first instruction after the link, ahead of the load of
 * curtnk at 0x1a98c.
 *
 * The loop bound is the BYTE numtank 0x38f90 (move.b / ext.w / cmp.w at
 * 0x1a9d8), the same roster count and the same shape comlink.c's transmit()
 * uses; 0x38f90 also carries the name simcpu, but this use is the roster
 * walk, so it is numtank.  simcur 0x36f02 is a WORD and is compared in
 * place (cmp.w 0x36f02,d0), as clrdest.c and scnlock.c have it.
 * struct tnkrec is rdbatl.c's, unchanged; tr_wait at 68 is repair.c's and
 * tnkmove.c's name.  usefuel 0x185b4 is simexec.c's, INVGet 0x2cdde and
 * INVSet 0x2ce54 are comlink.c's.  Nothing is coined but the function name.
 *
 * BYTE-IDENTICAL: 128 bytes, and identical in all 128 after every one of
 * the eight external longs is resolved from the object's own symbol table
 * and relocation stream and the real addresses patched in -- not merely
 * consistent with the mask.  The masked skeleton occurs exactly once in the
 * 0x30b90 text, at 0x1a982, so no PINNED entry is needed.
 *
 * Flags: the region's base (c068 -s, as68 -j -k -q -r -m -g, optimize
 * -r -x -a, c168 -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I)
 * plus -@leaidx and -@memarra, clrdest.c's, comlink.c's and repops.c's pair
 * for curtnk->tr_reg[k] and curtnk->tr_spcl[k]: the member offset takes an
 * address register with its own lea and the constant subscript rides as the
 * displacement (lea 14(a0),a0 / move.b 5(a0),d0 at 0x1a992, lea 70(a0),a0 /
 * clr.b 59(a0) at 0x1a9ea).  No new flag is needed.
 * Drop-one, every flag tested: -v (43 words out, the if/for collapse),
 * -C (39, and 8 bytes short), -@leaidx (17, and 2 bytes long), -@memarra
 * (13, and 2 bytes long) and c068 -s (5 -- the argument slot) all break it.
 * -p -i -b -k -y -z -h -q -B -E -F -G -H -S -O -R -I are inert here, and so
 * is every one of ASFLAGS and OPTFLAGS -- including as68 -r and -x, there
 * being no forward branch left to shorten and no switch.
 */
#include "portab.h"

EXTERN VOID usefuel();			/* 0x185b4 -- three off the tank's clock */
EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */
EXTERN VOID INVSet();			/* 0x2ce54 -- write a tank's register */

/* The cybertank record, as rdbatl.c, repair.c and comlink.c have it. */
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
EXTERN WORD simcur;			/* 0x36f02 -- its number */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in the roster */

VOID jamscan()
{
	WORD	i;

	usefuel();
	if (curtnk->tr_spcl[5]) {
		for (i = 0; i < numtank; i++)
			if ((INVGet(i, 59) & 15) == simcur)
				INVSet(i, 59, 0);
		curtnk->tr_reg[59] = 0;
		curtnk->tr_wait = 8;
	}
}
