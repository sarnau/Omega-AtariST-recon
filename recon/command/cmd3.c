/*
 * COMMAND3.C - the loader.
 *
 * Assembled with as68 -n: every call in the original is a jsr, including
 * Load's recursive self-call, which only a suppressed branch optimisation
 * explains.
 */
#include "portab.h"
#include "osbind.h"
#include "basepage.h"

EXTERN LONG _PSPVal;			/* basepage, set by crunts1.s */
EXTERN LONG _endgbl;			/* end of BSS, set by crunts1.s */

WORD Load(endadr, filename)
LONG endadr;
BYTE *filename;
{
	BYTE stkpad[32];			/* never read.  The test below compares this
								   frame's address with endadr and recurses
								   until the stack has descended past it, so
								   the frame is padded to get there faster. */

	if ((long)&endadr > endadr)
		Load(endadr, filename);
	if (Mshrink(0, _PSPVal, endadr - _PSPVal) < 0L) {
		puts("Can't free memory\n");
		return (0);
	}
	if (Pexec(0, filename, " ", ((struct b_page *)_PSPVal)->p_env) < 0L) {
		puts("Unable to exec\n");
		return (0);
	}
	puts("\033H\033JPlease re-boot your system.");
	while ((BYTE)-1)
		;
	Pterm(0);
}
