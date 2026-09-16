/*
 * CTRTEXT.C - one formatted line centred in a panel, at 0x23a5e.
 *
 * 94 bytes, one link a6 frame between hilite's rts at 0x23a5c and msgbox at
 * 0x23abc, and the frame is nothing but the 40-byte scratch buffer.
 *
 * The variadic tail goes the way parse.c's sprintf and ctrline.c's do, with
 * no va_list: the format and &fmt + 1 become the two arguments of doprnt's
 * "%r" conversion (the literal is this module's own copy at 0x34444 -- the
 * copy at 0x34440 belongs to the module above), so the caller's format is
 * re-parsed against the caller's own arguments.
 *
 * The centring is in logical units, four per character: the text starts at
 * x + w / 2 - 2 * strlen(), the midpoint of the field less half the string's
 * width, and prntat() at 0x15ba8 draws it.  Its callers pass w = 60 for the
 * panel body, so simset.c's ctrtext(8019, 8008, 60, 16, usrrec.ur_name) centres the
 * employee name over the 15 character columns from 8008 to 8068.
 *
 * -@bopvh: the subtraction has a call under its right operand, and the
 * original spills the left half long across it -- see the note at the end.
 */
#include "portab.h"

EXTERN VOID prntat();			/* 0x15ba8 -- printf at a logical position */
EXTERN VOID sprintf();			/* 0x300e4 */
EXTERN WORD strlen();			/* 0x2fd64 */

VOID ctrtext(y, x, w, colour, fmt)
WORD y;
WORD x;
WORD w;
WORD colour;
BYTE *fmt;
{
	BYTE buf[40];

	sprintf(buf, "%r", fmt, &fmt + 1);
	prntat(y, x + (w >> 1) - (strlen(buf) << 1), colour, buf);
}
