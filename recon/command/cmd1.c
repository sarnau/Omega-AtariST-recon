/*
 * COMMAND1.C - runtime glue, entry point and the loader.
 *
 * Assembled with as68 -n: every call in the original is a jsr, including
 * Load's recursive self-call, which only a suppressed branch optimisation
 * explains.
 */
extern long _PSPVal;			/* basepage, set by crunts1.s */
extern long _endgbl;			/* end of BSS, set by crunts1.s */

/* the trap wrappers return a long: Load tests the result with tst.l */
extern long trap();
extern long trap14();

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
	trap14(38, doset);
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
	if (trap(74, 0, _PSPVal, endadr - _PSPVal) < 0L) {
		puts("Can't free memory\n");
		return (0);
	}
	if (trap(75, 0, filename, " ", ((long *)_PSPVal)[11]) < 0L) {
		puts("Unable to exec\n");
		return (0);
	}
	puts("\033H\033JPlease re-boot your system.");
	for (;;)
		;
	trap(76, 0);
}
