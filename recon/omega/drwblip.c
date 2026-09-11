/*
 * DRWBLIP.C - paint one tank's blip on the tactical map, at 0x21f94.
 *
 * One function, 210 bytes, one link a6 frame and no tail gap.  The only
 * caller is the blink ticker at 0x22066 (mapblnk), which calls it from
 * 0x220bc, 0x220f4 and 0x2211a -- a scan of the text for "4eb9 0002 1f94"
 * finds those three and nothing else -- so the argument is a tank index.
 *
 * The blip is the 2x2 fillrec() the map draws for a tank: the tank's row
 * is register 23 and its column register 22 (the same two INVGet slots
 * that tnkat() at 0x20762 scans), and the map's origin in fillrec()'s
 * space is (8021, 8012), one logical unit per square, exactly as the
 * single-square repaint at 0x22126 has it.
 *
 * Colours.  With property 61 clear the rule is the one 0x22126 uses and
 * the two agree exactly: the tank the display is following blinks 4
 * against 7, every other tank blinks 1 against 0 -- written, as there, as
 * the plain assignment c = blink, since blink is only ever 0 or 1.  With
 * property 61 set the tank is painted 2 instead, or 3 on the bright half
 * of the phase if it is also the followed tank; 0x22126 has no counterpart
 * for that arm because it only has a square to go on and cannot ask about
 * 61.  The caller's ordering fits: it paints every 61 tank first, then
 * every non-61 tank over them, then the followed tank last.
 *
 * The two origin adds are written constant-first, 8021 + INVGet(...), not
 * INVGet(...) + 8021: the object computes the call first, moves the result
 * out to d1 with move.l, loads the constant into d0 and does add.w d1,d0.
 * The plain order compiles to jsr then addi.w #8021,d0.
 *
 * Flags: the baseline plus c168 -X.  Without it the hard (call) operand is
 * pushed and popped -- move.w d0,-(sp) / move.w #8021,d0 / add.w (sp)+,d0
 * -- at 0x21fa8/0x21fae and 0x21fc4/0x21fca, the only four mismatches in
 * the whole function; -X moves it to a data register instead, which is
 * what the image has.  No other flag is needed.
 *
 * No string literals are referenced.
 */
#include "portab.h"

EXTERN VOID fillrec();			/* 0x29626 -- fill a rectangle */
EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */

EXTERN BYTE blink;			/* 0x36f3a -- the flasher's phase */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */

VOID drwblip(n)
WORD	n;
{
	WORD	y;
	WORD	x;
	WORD	c;

	y = 8021 + INVGet(n, 23);
	x = 8012 + INVGet(n, 22);
	if (INVGet(n, 61)) {
		c = 2;
		if (n == curtank && blink)
			c = 3;
	} else if (n == curtank)
		c = blink ? 4 : 7;
	else
		c = blink;
	fillrec(y, x, y + 1, x + 1, c);
}
