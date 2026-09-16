/*
 * PNLTITL.C - the captioned panel heading, at 0x2389e.
 *
 * pnltitl(y, x, w, fmt, ...) draws the five-row title strip of a panel: a
 * solid bar in colour 1 from just under row y down to row y + 5, a one-pixel
 * rule in colour 8 along the bottom of it, the two end caps (tiles 36 and 37)
 * at the left and right of the strip, and the caption centred in the width.
 *
 * The two ends of each bar are computed here rather than left to fillrec()
 * because the strip has to be nudged a pixel: scalexy() converts the logical
 * corner to a pixel row, the row is stepped past the frame line, and on a
 * screen at least 300 rows tall it is stepped once more.  Feeding the pixel
 * row straight back into fillrec() is safe -- scalexy() passes anything at or
 * below 1000 through unchanged, so the second conversion is the identity.
 *
 * The caption is variadic with no va_list, so it goes out the way prnt() and
 * ctrline() do: "%r" hands doprnt the caller's own format and a pointer to
 * the caller's own arguments, and the conversion re-parses them.  A null fmt
 * draws the bar and the caps but no text, which is what msgbox6() relies on.
 *
 * It is called from 55 sites (scan: 4eb9 0002 389e over the text segment) --
 * the panel builders, msgbox6() at 0x23bac and prnask() at 0x23ce4 among them.
 *
 * Flags: -K for the cmpi.w against d0 that tests scrhigh().
 */
#include "portab.h"

EXTERN VOID scalexy();			/* 0x2be24 */
EXTERN WORD scrhigh();			/* 0x2a01c */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID ctrtext();			/* 0x23a5e */

VOID pnltitl(y, x, w, fmt, args)
WORD y;
WORD x;
WORD w;
BYTE *fmt;
WORD args;
{
	WORD y1;
	WORD y2;

	scalexy(y, x, &y1, &y2);
	y1++;
	if (scrhigh() >= 300)
		y1++;
	fillrec(y1, x, y + 5, x + w, 1);
	scalexy(y + 5, x, &y1, &y2);
	y2 = y1 + 1;
	if (scrhigh() >= 300)
		y2++;
	fillrec(y1, x, y2, x + w, 8);
	Tdraw(y + 1, x, 0, 36);
	Tdraw(y + 1, x + w - 4, 0, 37);
	if (fmt)
		ctrtext(y + 1, x, w, 16, "%r", fmt, &args);
}
