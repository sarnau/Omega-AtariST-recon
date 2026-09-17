/*
 * SNDFREE.C - releasing the combat sound effects, at 0x20024.
 *
 * The counterpart of sndload (0x283aa): that routine reads the seven
 * digitised effects into file groups 9 through 15, and this one hands the
 * same seven groups back when the simulation is torn down.  Its one caller,
 * the simulation's exit path at 0x2c7fc, runs it right after Tfree(5) and
 * Tfree(0) have given up the two resource libraries.
 *
 * Seven separate calls, not a loop: the group numbers are immediates in
 * ascending order with no counter and no frame -- link a6,#0, seven
 * move.w/jsr/addq.l #2 groups, unlk.  grpfree (0x4450) is the primitive
 * under Tfree, which is only a byte-argument wrapper around it.
 */
#include "portab.h"
#include "grpmem.h"
#include "sndfree.h"
#include "sndload.h"

VOID sndfree()
{
	grpfree(SG_TERMINAL);
	grpfree(SG_COLLIDE);
	grpfree(SG_EXPLODE);
	grpfree(SG_ENGINE);
	grpfree(SG_LASER1);
	grpfree(SG_LASER2);
	grpfree(SG_WINLOOP);
}
