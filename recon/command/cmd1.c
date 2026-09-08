/*
 * COMMAND1.C - runtime glue, entry point and the loader.
 *
 * Assembled with as68 -n: every call in the original is a jsr, including
 * Load's recursive self-call, which only a suppressed branch optimisation
 * explains.
 */
#include "osbind.h"
#include "basepage.h"

extern long _PSPVal;			/* basepage, set by crunts1.s */
extern long _endgbl;			/* end of BSS, set by crunts1.s */

long EndExt()
{
	return (_endgbl);
}

_main()
{
	main();
}

doset()
{
	long *p;

	p = (long *)0x420;
	*p = 0L;
}

main()
{
	puts("Loading...\n");
	Supexec(doset);
	Load(EndExt() + 0x100L, "OMEGA.PRG");
}

_initar()
{
}

Load(endadr, filename)
long endadr;
char *filename;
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
