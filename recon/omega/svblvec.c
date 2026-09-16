/*
 * SVBLVEC.C - the Supexec half of setvbl(), at 0x2c22a.
 *
 * setvbl() parks a slot number in mvslot and a handler in mvfunc and then
 * runs this in supervisor mode, where the VBL queue at 0x456 may be touched.
 * mvslot == -1 means "do nothing"; a slot at or above zero is emptied; any
 * other negative value asks for the handler to be installed in the first free
 * slot, whose index comes back as the result.  -1 comes back when there was
 * no free slot, so the two failure answers stay apart.
 *
 * Flags: the baseline plus -U for the queue address, which is added up in a
 * data register, and -M, which keeps the loop's own count out of the flags the
 * decrement left behind.
 */
#include "portab.h"

EXTERN WORD mvslot;				/* 0x3702a -- VBL slot setvbl() asked for */
EXTERN LONG mvfunc;				/* 0x37020 -- handler to install */

WORD svblvec()
{
	register LONG *vbl;
	register WORD n;
	register WORD i;

	if (mvslot == -1)
		return (0);
	n = *(WORD *)0x454L;			/* _nvbls */
	vbl = *(LONG **)0x456L;			/* _vblqueue */
	if (mvslot >= 0) {
		vbl[mvslot] = 0L;
	} else {
		for (i = 0; --n >= 0; vbl++, i++) {
			if (*vbl == 0L) {
				*vbl = mvfunc;
				return (i);
			}
		}
	}
	return (-1);
}
