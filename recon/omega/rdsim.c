/*
 * RDSIM.C - the .SIM read callback, at 0x24f8c.
 *
 * wrtsim's twin, and the reason omega_verify.py pins wrtsim to one address:
 * the two differ in nothing but the call target, which the object comparison
 * masks, so wrtsim.o matches the text here and at 0x1e130 as well as at its
 * own 0x2c9c8.  The three are separate functions -- this one and 0x1e130 call
 * Fread at 0x2f7c6, wrtsim calls Fwrite at 0x2f7e8 -- and only a disassembly
 * of the call target tells them apart.
 *
 * loadsim() at 0x24fb4 hands this to fileact() with mode 0 where savesim()
 * hands it wrtsim with mode 4.  A short read leaves the image half filled, so
 * the answer is true only on a full-length one.
 */
#include "portab.h"
#include "commons.h"
#include "osbind.h"
#include "rdsim.h"

BOOLEAN rdsim(fh)
WORD fh;
{
	return (Fread(fh, &simcpu, sizeof(simcpu)) == sizeof(simcpu));
}
