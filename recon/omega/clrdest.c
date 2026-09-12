/*
 * CLRDEST.C - two helpers the simulated-CPU opcodes share, at 0x1bac6.
 *
 * Two functions, 64 and 44 bytes, one link a6,#0 frame each and no tail
 * gap between or after them.  Neither is called from outside the opcode
 * region: clrdest() from 0x1bbc8, 0x1bd16, 0x1be0c, 0x1be8e, 0x1bf76 and
 * 0x1c324, simsfx() from 0x1bbf4, 0x1bd44, 0x1bdb4, 0x1be36 and 0x1bf00 --
 * eleven references, every one of them above the pair and inside the run
 * of opcode handlers that ends at 0x1c6c8.  0x1c324 is inside the function
 * at 0x1c120 that is being reconstructed in parallel, so that caller's
 * name is not settled.
 *
 * curtnk (0x36eea) is the state block of the tank the simulator is
 * currently running and simcur (0x36f02) its number; the whole 0x183xx..
 * 0x1c6xx region reads the block through the one pointer, 300-odd times,
 * always as curtnk->tr_reg[k] -- a BYTE array of OCPL variables at offset 70
 * of the block.  Four of those variables are fixed by the neighbours: 23
 * is the tank's row and 22 its column (the pair tnkcur() caches into
 * tnkrow/tnkcol and tnkat() matches on -- see tnkstep.c and mapcell.c),
 * and 21 and 20 are the destination row and column.  That last pair is
 * what the function ending at 0x1af3c writes: it sets var[21] and var[20]
 * to the current row and column plus the compass delta times a distance,
 * clamped to 0..63, which is a destination and not, as tnkstep.c guesses
 * for the same two registers, a previous position.
 *
 * clrdest() therefore stops the tank: it makes the destination the square
 * the tank already stands on.  Its callers are the ones that give up on a
 * move -- the mover at 0x1bb32 reaches it when the fuel variable (24) is
 * under 100 and the flag at block offset 11 is clear, having just returned
 * 0 for "destination reached" when var[23]/var[22] already equal
 * var[21]/var[20].
 *
 * simsfx() is the gate in front of sndfx() (0x20080): a simulated tank
 * makes a noise only when it is the tank the display is following
 * (curtank, 0x390da) and the tactical view is up -- dspmode() == 0 is the
 * close view, the same test tnkstep.c makes before redrawing it.  The call
 * sites pass small constants (2 from 0x1bbf0), which is what tnkrot.c and
 * tnkturn.c hand sndfx() directly when they know the tank is on screen.
 *
 * clrdest, simsfx, curtnk and simcur are my names; no committed module
 * names any of the four, and drwstep.c and explode.c refer to 0x36f02 by
 * address only.  dspmode, sndfx and curtank are spelled as dspmode.c,
 * tnkrot.c and tnkstep.c spell them.
 *
 * No string literals are referenced.
 *
 * BYTE-IDENTICAL: 108 bytes, and identical in all 108 after every one of
 * the five externals is resolved from the object's own symbol table and
 * relocation stream and patched in -- not merely consistent with the mask.
 * The masked skeleton of the module occurs exactly once in the 0x30b90
 * text, at 0x1bac6, and so does each function on its own: clrdest alone
 * matches only 0x1bac6 and simsfx alone only 0x1bb06.  No PINNED entry is
 * needed for either.
 *
 * Flags: the baseline plus -@leaidx and -@memarra, which are the load and
 * store halves of one shape -- curtnk->tr_reg[k] takes the member offset into
 * an address register with a lea of its own and leaves the constant
 * subscript as the displacement on top of it.  Without -@leaidx the load
 * becomes move #70,d0 / move.b 23(a0,d0.w),d0; without -@memarra the store
 * becomes adda.l #70,a0.  -@memarr does not reach the store side here.
 * -v, -C, -R and c068 -s are load-bearing too; every other baseline flag,
 * and every ASFLAGS and OPTFLAGS flag, is inert in this module.
 */
#include "portab.h"

EXTERN WORD dspmode();			/* 0x202ca -- which battle view is up */
EXTERN VOID sndfx();			/* 0x20080 -- play one sound effect */

EXTERN struct tnkrec {
	BYTE	tr_pad0[70];
	BYTE	tr_reg[98];		/* 70 -- the OCPL variables, as rdbatl.c has it */
} *curtnk;				/* 0x36eea -- the running tank's block */
EXTERN WORD simcur;			/* 0x36f02 -- its tank number */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */

VOID clrdest()
{
	curtnk->tr_reg[21] = curtnk->tr_reg[23];
	curtnk->tr_reg[20] = curtnk->tr_reg[22];
}

VOID simsfx(fx)
WORD	fx;
{
	if (curtank == simcur && !dspmode())
		sndfx(fx);
}
