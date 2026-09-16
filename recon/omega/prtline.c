/*
 * PRTLINE.C - one indented body line of the printed report, at 0x246be.
 *
 * One function, 48 bytes, a single link a6 frame and no tail gap (the rts
 * ends at 0x246ee).  Its module data is the eight bytes at 0x348d4,
 * "%10 %r" plus its pad byte, which is exactly what the object emits.
 *
 * This is the printer/listing module, not the file selector: 0x23fda formats
 * a line into an 80-column buffer with sprintf, ships it a character at a
 * time, then counts the line -- at 66 it zeroes prnline and bumps the page
 * number at 0x36fb0.  So prnline (0x36fb2) is the current line on the page,
 * endpage (0x23ef0) fills the rest of the page when prnline is non-zero, and
 * this wrapper leaves ten lines of bottom margin before it prints.
 *
 * The format is doprnt's own extension language, already reconstructed in
 * doprint.c: "%10 " is width 10 on the no-op directive ' ', i.e. a ten column
 * indent, and "%r" consumes a format pointer and an argument pointer and
 * recurses -- which is why the caller's own varargs reach it as &args.  The
 * three call sites agree that this is variadic: 0x1f9e0 and 0x1fa32 pass
 * ("%(_%)", 70) for a rule, 0x95e0 passes ("%s", buf).
 *
 * Flags: the region's default set, nothing added.
 */
#include "portab.h"

EXTERN VOID endpage();			/* 0x23ef0 */
EXTERN VOID prnt();			/* 0x23fda */

EXTERN WORD prnline;			/* 0x36fb2 */

VOID prtline(fmt, args)
BYTE *fmt;
WORD args;
{
	if (prnline >= 56)
		endpage();
	prnt("%10 %r", fmt, &args);
}
