/*
 * SKIP.C - blank lines in the printed report, at 0x24252.
 *
 * One function, and the smallest member of the report-printing group that
 * runs from 0x23ea8 to 0x246be: prnt (0x23fda) is the engine that takes a
 * format string of the report's own "%(", "%)", "%nn" codes, and prnt(0L)
 * with no format simply ends the line.  skip(n) calls it until the counter
 * runs below zero, so skip(1) leaves two blank lines -- the report's own
 * call sites (0x1f9e8 onwards: the EMPLOYEE EVALUATION form, and 0x24272,
 * the ORGANIZATION OF STRATEGIC INTELLIGENCE title page) alternate skip
 * with a centred line, which is where the off-by-one reads as "leave this
 * many blank lines after the line just printed".
 *
 * The one flag this module needs beyond the group default is -M: the
 * original does not take the branch from the decrement's own flags, it
 * reloads n and tests it (movew 8(a6),d0 / tstw d0 / bge), which is exactly
 * what "bring a memory operand into CR before comparing it" produces.
 * Without it the module is 26 bytes instead of 32.
 */
#include "portab.h"

EXTERN VOID prnt();			/* 0x23fda -- the report formatter; a null
					   format is a bare end-of-line */

VOID skip(n)
WORD n;					/* blank lines wanted, less one */
{
	while (--n >= 0)
		prnt(0L);
}
