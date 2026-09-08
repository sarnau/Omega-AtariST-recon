/*
 * COMMAND1.C - runtime glue and entry point.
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
