/*
 * DSPMODE.C - which of the three battle-display views is up, at 0x202ca.
 */
#include "portab.h"
#include "dspmode.h"
#include "optchk.h"

WORD dspmode()
{
	return (optchk(OPT_SATVIEW) ? DV_SATELLITE : optchk(OPT_NOGRAPH));
}
