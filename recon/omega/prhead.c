/*
 * PRHEAD.C - the section heading of a printed report, at 0x2466e.
 *
 * One function, 80 bytes, a single link a6 frame with no locals and no tail
 * gap.  The function above ends at 0x2466c (unlk/rts after the chassis-report
 * switch that begins at 0x24272) and the one below starts at 0x246be, so the
 * boundaries are exact.
 *
 * It belongs to the hardcopy module that runs from 0x23f14 to 0x246bd: the
 * report writer that prints a cybertank design, an AI capsule design or a
 * battle simulation on the printer.  Its three callees are that module's
 * primitives:
 *
 *   prnt  0x23fda  prnt one formatted line.  A varargs printf for the
 *                    printer: sprintf(buf, "%r", fmt, &fmt + 1) expands the
 *                    format, the text goes out a character at a time through
 *                    prnout (0x2fc8a, string.c), and the module's line
 *                    counter at 0x36fb2 throws a page and reprints the
 *                    "O R G A N I Z A T I O N" banner every 66 lines.  A
 *                    null format prints an empty line.  Its own diagnostic
 *                    string "String to long on prnt %d" at 0x344b8 attests
 *                    the word "prnt" for this family.
 *   skip  0x24252  while (--n >= 0) prnt(0L) -- blank lines.
 *   ctrline 0x241c2  the same varargs expansion, then the text is centred in
 *                    a 90-column field before prnt("%s", buf).
 *
 * The format escapes are the report writer's own, not C's: "%10 " indents ten
 * columns and "%(_%)" fills to the width given by the next argument with the
 * character between the parentheses -- so "%10 %(_%)" with 69 is a rule of 69
 * underscores starting in column 11.  0x2438c uses the same directive as
 * ctrline("%(-%)", 48).
 *
 * All four callers pass a spaced-out section title: "C H A S S I S" (0x9788),
 * "A I" (0x99a6), "A I   C A P S U L E" (0x9ab2) and "S T A T U S" (0x1fc8e).
 * The title is passed straight through as ctrline's format string, which is
 * why it is a format and not a "%s" argument.
 *
 * The two rules are two separate string literals in the source: the image
 * holds "%10 %(_%)" twice, at 0x348c0 and 0x348ca, and Alcyon does not pool
 * identical literals.
 *
 * Flags: the region's base set, unchanged -- no named flag and no -W.
 */
#include "portab.h"

EXTERN VOID prnt();			/* 0x23fda -- printf one line to the printer */
EXTERN VOID skip();			/* 0x24252 -- n + 1 blank lines */
EXTERN VOID ctrline();			/* 0x241c2 -- printf one centred line */

VOID prhead(title)
BYTE *title;
{
	prnt("%10 %(_%)", 69);
	skip(1);
	ctrline(title);
	prnt("%10 %(_%)", 69);
	skip(3);
}
