/*
 * COMMAND1.C - runtime glue, entry point and the loader.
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

LONG EndExt()
{
	return (_endgbl);
}

VOID _main()
{
	main();
}

VOID doset()
{
	long *p;

	p = (long *)0x420;
	*p = 0L;
}

VOID main()
{
	puts("Loading...\n");
	Supexec(doset);
	Load(EndExt() + 0x100L, "OMEGA.PRG");
}

VOID _initar()
{
}

WORD Load(endadr, filename)
LONG endadr;
BYTE *filename;
{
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
	for (;;)
		;
	Pterm(0);
}
