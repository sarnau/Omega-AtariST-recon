/*
 * COMMAND2.C - console output.
 *
 * Assembled without -n, which is what turns the two calls to PTPut into
 * bsr.s - the only two shortened calls in the original.
 */
extern long _PSPVal;			/* basepage, set by crunts1.s */
extern long _endgbl;			/* end of BSS, set by crunts1.s */

/* the trap wrappers return a long: Load tests the result with tst.l */
extern long trap();
extern long trap14();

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
