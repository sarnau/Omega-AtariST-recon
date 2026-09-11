/*
 * CTRLINE.C - centre one formatted line on the printed page, at 0x241c2.
 *
 * The report printer's companion to prnt() at 0x23fda, which is the
 * paginating printf this one hands its finished text to.  Both forward their
 * variadic tail the way parse.c's sprintf does, through doprnt's %r: the
 * format and &fmt + 1 become the two arguments of a "%r" conversion, so the
 * caller's own format is re-parsed against the caller's own arguments.
 *
 * The centring is a right shift inside the buffer, not a pad written in
 * front: memmove_src2dest() moves the text up by pad bytes and memset()
 * fills the hole with spaces.  The field is 90 columns wide, while the
 * buffer -- and the count handed to the move -- is 80, which is prnt's
 * own limit.
 *
 * Its callers are the title block at 0x24272 and the rest of the report
 * writers from 0x1f9fa on; 0x24288 passes the literal "O R G A N I Z A T I O
 * N" and 0x242bc the "S T R A T E G I C    I N T E L L I G E N C E" beneath
 * it, which is what says the text is centred rather than indented.
 */
#include "portab.h"

EXTERN VOID prnt();			/* 0x23fda, the paginating printer printf */
EXTERN VOID sprintf();			/* 0x300e4 */
EXTERN VOID memmove_src2dest();		/* 0x30894 */
EXTERN VOID memset();			/* 0x308d4 */
EXTERN WORD strlen();			/* 0x2fd64 */

VOID ctrline(fmt)
BYTE *fmt;
{
	WORD pad;
	BYTE buf[80];

	sprintf(buf, "%r", fmt, &fmt + 1);
	pad = (90 - strlen(buf)) / 2;
	memmove_src2dest(buf, buf + pad, 80 - pad);
	memset(buf, pad, ' ');
	prnt("%s", buf);
}
