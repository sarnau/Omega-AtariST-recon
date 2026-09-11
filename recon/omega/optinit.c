/*
 * OPTINIT.C - reset the display option word at battle start, at 0x2026a.
 *
 * One function, 52 bytes, one link a6,#0 frame and no tail gap; it runs to
 * the forwarder at 0x2029e.  No locals, no arguments, no return value.
 *
 * The option word is the WORD at 0x39278 that optchk() (0x202ac) ands its
 * mask against.  This routine zeroes it with a direct `clr.w 0x39278' -- not
 * through the setter -- and then turns bits 32 and 64 back on with two calls
 * to the setter at 0x202f4, one bit per call.  The setter takes the mask
 * first and the on/off flag second (it reads fp+8 as a WORD and fp+11 as the
 * low byte of the second word), so both calls are optset(bit, 1) and both
 * push `movew #1' then `movew #<bit>'.  Finally curtank (0x390da, the BYTE
 * naming the tank the display follows) is cleared back to tank 0, again a
 * `clr.b' rather than a load and store.
 *
 * Two callers, both battle entry points:
 *   0x1e692  the battle-screen setup -- setshow(0), two Tdraw()s,
 *            mnubar(4, 0, 1, 2, 3), scrflip, then it prints
 *            "         BATTLE SIMULATION"
 *            (0x331d2) or "       CLEARANCE EVALUATION" (0x33208), builds
 *            the battlefield file name with the "FLD"/"FL" extensions at
 *            0x33204 and 0x33238, calls this, and goes on to 0x21d66.
 *            This is the "at battle start" site.
 *   0x1f016  the saved-simulation reader -- it bumps 0x390b2 by 1024 into
 *            0x39230, calls this, then Fread()s the 272-byte block at
 *            numtank (0x38f90).  Loading a saved battle re-initialises the
 *            options the same way.
 *
 * Flags: the round baseline, nothing extra.
 */
#include "portab.h"

EXTERN VOID optset();			/* 0x202f4 -- set or clear option bits */

EXTERN WORD optword;			/* 0x39278 -- the display option word */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */

VOID
optinit()
{
	optword = 0;
	optset(32, 1);
	optset(64, 1);
	curtank = 0;
}
