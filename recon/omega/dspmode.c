/*
 * DSPMODE.C - which of the three battle-display views is up, at 0x202ca.
 */
#include "portab.h"

EXTERN WORD optchk();			/* 0x202ac */

WORD dspmode()
{
	return (optchk(2) ? 2 : optchk(1));
}
