/*
 * WRTSIM.C - the .SIM write callback, at 0x2c9c8.
 *
 * One of the file callbacks handed to the file walker at 0x2cc86: it writes
 * the whole simulation image in a single Fwrite and reports success only on a
 * full-length write.  The 272 is the image size, and appears twice because the
 * count and the check are separate expressions in the source.
 */
#include "portab.h"
#include "commons.h"
#include "osbind.h"
#include "wrtsim.h"

BOOLEAN wrtsim(fh)
WORD fh;
{
	return (Fwrite(fh, &simcpu, sizeof(simcpu)) == sizeof(simcpu));
}
