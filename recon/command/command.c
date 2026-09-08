/*
 * COMMAND.C - bootstrap loader for OMEGA.PRG
 *
 * Function order in this file is significant: Alcyon C emits functions in
 * source order, and the original links as
 *   EndExt, _main, doset, main, _initar, Load, PTPut, puts, putchar
 */

extern long _PSPVal;			/* basepage, set by crunts1.s */
extern long _endgbl;			/* end of BSS, set by crunts1.s */

/* the trap wrappers return a long: _Load tests the result with tst.l */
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

PTPut(ch)
char ch;
{
	if (ch == '\n')
		trap(2, '\r');
	trap(2, ch);
}

puts(sp)
char *sp;
{
	while (*sp) {
		PTPut(*sp);
		sp++;
	}
}

putchar(ch)
char ch;
{
	PTPut(ch);
}
