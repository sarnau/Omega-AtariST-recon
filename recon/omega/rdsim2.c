/*
 * RDSIM2.C - the second .SIM read callback, at 0x1e130.
 *
 * rdsim's body twice over.  0x1e130 and 0x24f8c are separate functions with
 * identical text -- link a6,#0, push 272, pea simcpu, push the handle, call
 * Fread at 0x2f7c6, compare the word result against 272, seq/and #1 -- and
 * only the disassembly of the call target tells them apart.  wrtsim at 0x2c9c8 is the third copy, differing
 * in the call target alone (Fwrite, 0x2f7e8), which is why omega_verify.py
 * has to pin it.
 *
 * The two readers split by caller.  loadsim() at 0x24fb4 hands rdsim to
 * fileact() with mode 0, and it sits beside the rest of the load/save
 * family; this one is handed to fileact() with mode 2 -- open, act, close,
 * never create -- by the two places that only want to look at a simulation
 * file rather than load it: opensim() at 0x1ec36 (0x1ec78) and prnsim() at
 * 0x1fbfc (0x1fc20).  Both pass (2, name, 0, rdsim2, (BYTE) -1); both are
 * committed, and both already declare the name.
 *
 * A short read leaves the 272-byte image half filled, so the answer is true
 * only on a full-length one.  numtank is simcpu[0], so a failed read is also
 * a wrecked roster -- opensim() puts up its error and reloads.
 */
#include "portab.h"

EXTERN WORD Fread();			/* 0x2f7c6 */

EXTERN BYTE simcpu[];			/* 0x38f90, the 272-byte simulation image */

BOOLEAN rdsim2(fh)
WORD fh;
{
	return (Fread(fh, simcpu, 272) == 272);
}
