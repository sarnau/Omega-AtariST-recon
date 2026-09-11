/*
 * CLRTNKS.C - take every tank back off the battlefield, at 0x2029e.
 *
 * Fourteen bytes, one link a6,#0 frame, no tail gap: 0x2029c is the rts of
 * the battle-start option init at 0x2026a and 0x202ac is optchk's link.
 * The whole function is
 *	link a6,#0 / jsr 0x2041a / unlk a6 / rts
 * so it is a bare forwarder to fldclr, which wipes bit 7 (the tank flag)
 * from all 4096 cells of fldmap and leaves the terrain alone.
 *
 * WHY A FORWARDER.  Not a linkage artifact.  fldclr has nine call sites --
 * 0x1060, 0x17fa, 0x1832, 0x1dcc, 0x1e02, 0x206e, 0x30a0, 0x21dc4 and this
 * one -- and the eight direct ones sit in functions at 0x105c, 0x178e,
 * 0x1826, 0x1dba, 0x1df2, 0x204e, 0x2f38 and 0x21d66.  OMEGA.PRG is a
 * single non-overlaid GEMDOS program, so nothing stopped 0x1e692, the one
 * function that goes through here, from calling fldclr itself.  It is a
 * named alias, and the image is full of them: 0x1c9be, 0x1c9cc, 0x1c9da
 * and 0x1c9e8 are four consecutive fourteen-byte forwarders to 0x2bb5e,
 * 0x2bc8c, 0x2bcb0 and 0x2c512; 0x15fa4 and 0x15fd8 are two more; and
 * 0x29d5e forwards to scrflip at 0x29d6c with no caller at all.
 *
 * THE CALLER.  Exactly one, at 0x1ec28, inside the 1444-byte simulation
 * loader at 0x1e692.  That function calls the battle-start option init at
 * 0x2026a early (0x1e80c), then near the end compares the tanks it found
 * (0x36f2a) against numtank; if they match it returns TRUE, otherwise it
 * prints "\nOne or more tanks were not located on the ID Disc.  ", "The
 * battlefield map and all tanks must be on the same disc " and "in order
 * to run a simulation.\n", beeps (0x2cfac), waits for a key (kbwait,
 * 0x15792), clears the mode word 0x38f8e and calls here before returning
 * FALSE.  So this is the abort arm of a failed load: the tanks that were
 * placed get taken off the map again.  The name is coined from that -- it
 * is the erase twin of drwtnks, and deliberately not "tnkclr", which
 * gtclear.c already uses for the BYTE tank-colour global.
 *
 * NOT DISTINGUISHABLE FROM THE OBJECT: writing the body as
 * "return (fldclr());" with WORD types assembles to the same fourteen
 * bytes (verified, 0 mismatches).  VOID is chosen because fldclr.c
 * defines fldclr as VOID and the caller discards the result.
 *
 * PINNING IS REQUIRED.  The object's relocation stream masks both halves
 * of the jsr operand, leaving the skeleton 4e56 0000 4eb9 ---- ---- 4e5e
 * 4e75.  Locating that in the text finds nine addresses: 0x15fa4, 0x15fd8,
 * 0x1c9be, 0x1c9cc, 0x1c9da, 0x1c9e8, 0x2029e, 0x29d5e and 0x2d87c.
 * Resolving the relocated long at each gives jsr targets 0x2c38e, 0x2c4c2,
 * 0x2bb5e, 0x2bc8c, 0x2bcb0, 0x2c512, 0x2041a, 0x29d6c and 0x7caa -- the
 * object's only external is _fldclr, so 0x2029e is the sole candidate that
 * can be this module.  omega_verify.py needs PINNED["clrtnks"] = 0x2029e.
 *
 * Flags: the baseline, unchanged.
 */
#include "portab.h"

EXTERN VOID fldclr();			/* 0x2041a -- clear bit 7 of all 4096 cells */

VOID clrtnks()
{
	fldclr();
}
