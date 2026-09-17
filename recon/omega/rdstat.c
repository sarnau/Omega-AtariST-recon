/*
 * RDSTAT.C - the battle-status read step, at 0x1fffc.
 *
 * rdsim()'s and rdfld()'s twin one block over: a single Fread of the
 * 48-byte simulation status record at 0x392aa, true only on a full-length
 * read.  The loader at 0x1f016 reads simcpu (272) and fldmap (4096) inline
 * and then calls this for the third record of the saved game.
 *
 * The record holds the turn counter (0x392aa, cleared at battle start,
 * bumped once per pass at 0x1c4a2 and tested against 5120 at 0x1c766 and
 * 0x1c7a8), the three side-strength words 0x392ac/0x392ae/0x392b0, the
 * live tank count 0x392b2 that 0x1c46a copies out of numtank, and
 * 0x392b4/0x392b6/0x392b9.
 *
 * wrtstat() at 0x1c944 is the write half: the same function with Fwrite
 * (0x2f7e8) in place of Fread (0x2f7c6), which is exactly the ambiguity
 * omega_verify.py already pins wrtsim for.  This module needs a PINNED
 * entry for the same reason.
 */
#include "portab.h"
#include "commons.h"
#include "osbind.h"
#include "rdstat.h"

BOOLEAN rdstat(fh)
WORD fh;
{
	return (Fread(fh, &simstat, sizeof(simstat)) == sizeof(simstat));
}
