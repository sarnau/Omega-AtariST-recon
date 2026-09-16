/*
 * CYBERR.C - the illegal-cybertank box, at 0x2d05c.
 *
 * The copy protection's own failure dialog: save the screen, draw a four-line
 * message box on the back buffer -- the second line is empty, so a null
 * pointer goes in its place -- wait out the descending tone, and put the
 * screen back.  The label count accessor after it belongs to the parser and
 * only shares the object.
 *
 * Ghidra calls these error_illegal_cybertank and
 * get_number_of_defined_labels.
 *
 * Flags: as txtres.c plus -W.  The draw-target argument is move.b #-1 with an
 * ext.w after it; dlgtone.c above returns the same constant without one, so
 * the two cannot be one object.
 */
#include "portab.h"

EXTERN VOID scrcopy();			/* 0x29e16 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID msgbox();			/* 0x23abc */
EXTERN VOID dtone();			/* 0x2cff2 */
EXTERN VOID scrflip();			/* 0x29d6c */

/*
 * This file's own bss (c068 -G), in the image's order: 0x3736c..0x373ee.
 * The parser's character-class table (filled by parsinit.c, read by
 * pfindtok.c) and its label count (plabela.c, pvarset.c, pisvlab.c).
 */
BYTE gParserTokenTable[128];		/* 0x3736c */
WORD nlabels;				/* 0x373ec -- the parser's label count */

VOID error_illegal_cybertank()
{
	scrcopy();
	setshow((BYTE) -1);
	msgbox("Security Breach", 0L, "Illegal Cybertank", "Access Code");
	dtone();
	scrflip();
}

WORD numlab()
{
	return (nlabels);
}
