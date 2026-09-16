/*
 * TIMER.C - the 200 Hz clock, at 0x2b03a.
 *
 * Ghidra calls the three time_read_hz200, time_startup and time_shutdown;
 * shortened here because timrd (dlgtone.c) and shz200 (mouvbl.c) already
 * hold the obvious names.
 *
 * _hz_200 at 0x4ba is in protected memory, so the read itself is shz200
 * just above this module and it has to run in supervisor mode.  Two ways
 * in: the VBL handler is already there -- vblidle says so -- and so is
 * anything whose stack sits below the program, which is what comparing the
 * address of a frame byte against the module's own text address tests.
 * Otherwise it costs a Supexec, XBIOS 38.  0x2ada2 and 0x2ade4 use the same
 * test on a char parameter instead of a local.
 *
 * Flags: the baseline set.
 */
#include "portab.h"

EXTERN LONG shz200();			/* 0x2b02e */
EXTERN LONG trap14();			/* 0x00064 -- crunts1.s: XBIOS, trap #14 */

EXTERN BYTE vblidle;			/* 0x3574c -- the VBL is inside the idle timer */

EXTERN LONG ghz200;			/* 0x37362 -- the tick count startup latched */

LONG rhz200()
{
	BYTE stk[2];			/* only its address is read */

	if (vblidle || (LONG) &stk[1] < (LONG) rhz200)
		return (shz200());
	else
		return (trap14(38, shz200));
}

VOID timinit()
{
	ghz200 = rhz200();
}

VOID timterm()
{
}
