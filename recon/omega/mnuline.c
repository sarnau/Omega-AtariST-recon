/*
 * MNULINE.C - draw one menu or panel line, at 0x23474.
 *
 * The one line-painter the whole menu system goes through: the bar titles at
 * 0x226f6, the drop-down's own title at 0x22a5c and its items at 0x22aee, and
 * the sub-menu item at 0x2720c -- four sites, each pushing 18 bytes, which is
 * the eight parameters below.  y and x are the logical coordinates scalexy()
 * converts, wid is the field width in characters, str the text, key the item's
 * accelerator, iflag the item's own flag byte and mflag the menu's.
 *
 * A wid of zero means measure it: the text, two columns for the icon pair if
 * there is one, two for the frame, and two more for the "^X" an accelerator
 * that is not a plain lower-case letter has drawn at the right-hand end.  The
 * measured width is written back into the parameter because everything after
 * it uses wid, and pwid -- four logical units per character -- is the span in
 * the coordinates fillrec() and Tdraw() take.
 *
 * mflag bit 4 is the raised line the drop-down's title uses: the text moves
 * down a row and the background is drawn as two rectangles, the body in
 * colour 1 from just under the top edge and a one-pixel rule in colour 8 at
 * the bottom.  Both edges are worked out in pixels, which is why scalexy() is
 * called here and the result handed straight back to fillrec() -- anything
 * below 1000 passes through scalexy() unchanged, so the second conversion
 * inside fillrec() is a no-op.  scrhigh() >= 300 is the tall screen, where
 * the rule needs the extra scan line.  Without bit 4 it is one flat fill.
 *
 * A name beginning '(' is the check-box form and goes through the "%(%c%1g%)"
 * conversion with the second character as the label and the field width as
 * the count; the literal is written twice because Alcyon pools no strings and
 * the image has it twice, at 0x339e2 and 0x339ec.  Otherwise mflag bit 2
 * centres the text -- x + (wid - strlen) * 2 is half the slack -- and the
 * plain case indents past the frame, and past the icon as well when there is
 * one.  iflag bit 0 (MI_DISABLED) picks the colour, 25 (grey) instead of
 * -2, prntat's normal one; bit 2 (MI_CHECKED) draws the 0x7f tick at the left.
 *
 * Flags: -Q for the ?: terms, which are all arguments or addends, and -K for
 * cmpi.w against the height scrhigh() returned.  Two more this module is the
 * first to need are in the report: -@bopnr and -@callcr.
 */
#include "portab.h"
#include "ctype.h"
#include "menu.h"
#include "string.h"

EXTERN VOID prntat();			/* 0x15ba8 -- printf at a logical position */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN VOID Tdraw();			/* 0x17208 -- resource image (grp, idx) */
EXTERN WORD scrhigh();			/* 0x2a01c */

VOID mnuline(y, x, wid, str, key, iflag, img, mflag)
WORD y;
WORD x;
WORD wid;
BYTE *str;
WORD key;
WORD iflag;
WORD img;
WORD mflag;
{
	WORD ty;
	WORD bot;
	WORD colour;
	WORD top;
	WORD pwid;

	colour = (iflag & MI_DISABLED) ? 25 : -2;
	ty = y;
	if (!wid)
		wid = strlen(str) + (img ? 2 : 0) + 2 + ((key && !islower(key)) ? 2 : 0);
	pwid = wid * 4;
	if (mflag & MN_TALL)
	{
		ty++;
		scalexy(y, x, &top, &bot);
		if (scrhigh() >= 300)
			top++;
		top++;
		fillrec(top, x, y + 5, x + pwid, 1);
		scalexy(y + 5, x, &top, &bot);
		bot = top + 1;
		if (scrhigh() >= 300)
			bot++;
		fillrec(top, x, bot, x + pwid, 8);
	}
	else
	{
		fillrec(y, x, y + 4, x + pwid, 1);
	}
	if (img)
	{
		Tdraw(ty, x, img >> 7, img & 127);
		Tdraw(ty, x + pwid - 4, img >> 7, (img & 127) + 1);
	}
	if (str[0] == '(')
	{
		if (img)
			prntat(ty, x + 4, colour, "%(%c%1g%)", wid - 2, str[1]);
		else
			prntat(ty, x, colour, "%(%c%1g%)", wid, str[1]);
	}
	else if (mflag & MN_CENTRED)
	{
		prntat(ty, x + (wid - strlen(str)) * 2, colour, str);
	}
	else
	{
		prntat(ty, x + 4 + (img ? 4 : 0), colour, str);
	}
	if (key && !islower(key))
		prntat(ty, x + pwid - 8 - (img ? 4 : 0), colour, "^%c", key | 64);
	if (iflag & MI_CHECKED)
		prntat(ty, x + (img ? 4 : 0), colour, "\177");
}
