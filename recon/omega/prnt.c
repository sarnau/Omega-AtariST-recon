/*
 * PRNT.C - the printer's formatted line writer, at 0x23fda.
 *
 * One function, 488 bytes, in the report module that runs from 0x23ea8 to
 * 0x246ee: prnopen at 0x23ea8 sets the title and clears the counters, prnwait
 * at 0x23f14 waits the printer out, ctrline at 0x241c2 centres a line, and
 * skip at 0x24252 emits blank ones -- it calls this with a null format,
 * which is the `if (fmt)' below.  0x24272 is the report itself, the
 * "O R G A N I Z A T I O N / O F / S T R A T E G I C  I N T E L L I G E N C E"
 * cover page and the cybertank listings under it.
 *
 * Every line of the report comes through here.  The format is expanded by
 * sprintf's %r -- doprint.c's recursion directive, a format plus an argument
 * pointer -- into an 82-byte buffer, and the buffer is then written a
 * character at a time through prnout, stopping the moment prnwait says the
 * user has given up on the printer.  A line longer than 80 characters is a
 * programming error, so it goes to Error() in three thirty-character pieces,
 * each nul-terminated in place: that is why line[30] and line[60] are
 * cleared, and why the second and third pieces start at 31 and 61.
 *
 * The running head is printed from inside prnt itself, by recursion, and only
 * from the second page on -- prtpage is still zero while the cover page is
 * being built.  prnline is bumped across the recursive call and put back
 * afterwards so the head does not try to prnt a head of its own.  The two
 * centring counts are the report's own arithmetic: the design name sits at
 * the left, the title in the middle and "Page nn" at the right of a 132
 * column line.
 *
 * Names: prnt, prnwait, skip and the four counters are coined; the module
 * has no strings that name them; the error message below says "print",
 * the image's own text at 0x344b8 (not "prnt").  Error at 0x15be4 is the library's developer
 * alert, called from 56 sites and formatting through "Error: %r".
 *
 * Flags: the usual set for this cluster plus -K (cmpi against a computed
 * value: the strlen compare is cmpi.w #80,d0), -V (a frame address is not
 * folded with a constant: &line[31] is a lea and an add.l #31, not
 * pea -131(fp)) and -@bopvh, which is new -- see the note at the end of this
 * file.
 */
#include "portab.h"

EXTERN VOID prnout();			/* 0x2fc8a, GEMDOS Cprnout */
EXTERN VOID skip();			/* 0x24252, n blank lines */
EXTERN VOID getname();			/* 0x2ef2e, base name of a path */
EXTERN VOID sprintf();			/* 0x300e4 */
EXTERN VOID Error();			/* 0x15be4, the developer alert */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN BOOLEAN prnwait();			/* 0x23f14, printer ready and not cancelled */

EXTERN BYTE simname[];			/* 0x38eb2, the loaded design's file name */
EXTERN BYTE *prttitl;			/* 0x36fa8, the report's title */
EXTERN BYTE prthdr;			/* 0x36fac, prnt a running head */
EXTERN WORD prtpage;			/* 0x36fb0, page number, 0 on the first */
EXTERN WORD prnline;			/* 0x36fb2, line within the page */

VOID prnt(fmt, args)
BYTE *fmt;
WORD args;
{
	BYTE name[80];
	BYTE line[82];
	BYTE *p;

	if (!prnline && prtpage && prthdr) {
		prnline++;
		skip(2);
		getname(simname, name);
		prnt("%10 %s%( %)%s%( %)Page %02d", name,
		     35 - strlen(name) - strlen(prttitl) / 2, prttitl,
		     28 - strlen(prttitl) + strlen(prttitl) / 2, prtpage);
		skip(3);
		prnline--;
	}
	if (fmt) {
		sprintf(line, "%r", fmt, &args);
		if (strlen(line) > 80) {
			Error("String to long on print %d", strlen(line));
			line[30] = 0;
			Error("'%s'", line);
			line[60] = 0;
			Error("'%s'", &line[31]);
			Error("'%s'", &line[61]);
		}
		p = line;
		while (*p && prnwait())
			prnout(*p++);
	}
	if (prnwait())
		prnout('\n');
	if (++prnline >= 66) {
		prnline = 0;
		prtpage++;
	}
}
