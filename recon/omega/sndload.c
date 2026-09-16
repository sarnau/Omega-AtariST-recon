/*
 * SNDLOAD.C - bringing in the combat sound effects, at 0x283aa.
 *
 * Seven digitised effects, each read into a file group of its own, in the
 * order groups 9 through 15 are numbered.  The counterpart at 0x20024
 * releases the same seven groups when the simulation is torn down, and the
 * player at 0x2f15e names them by those numbers.
 *
 * Nothing here needs a frame: link a6,#0, seven calls, unlk.  The first
 * argument is the file-search mode handed down to the drive walker and is
 * zero in every call, so each one opens with a plain clr.w.
 */
#include "portab.h"

EXTERN VOID grpload();			/* 0x04556 */

VOID sndload()
{
	grpload(0, "termina.ibm", 9);
	grpload(0, "collide.ibm", 10);
	grpload(0, "expl_2.ibm", 11);
	grpload(0, "engine.ibm", 12);
	grpload(0, "laser1.ibm", 13);
	grpload(0, "laser2.ibm", 14);
	grpload(0, "win_loop.ibm", 15);
}
