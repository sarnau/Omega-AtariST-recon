/*
 * VARPROC.C - the simulator's register page, at 0x0bb34..0x0bfa6 (1138 bytes)
 * and 4 bytes of .data ("%3d", 0x31fa2).
 *
 *   0x0bb34  varproc   952  item procedure of the register list (simset area)
 *   0x0beec  keymatch  186  does a typed key match an item's shortcut code
 *
 * VARPROC is installed as tag 34 by the dialog built at 0x5014.  Messages:
 *   -2  hit test: unscale() the point into the list's cells; a row lands if
 *       the column is 0..65 and the page's register list (varlist[varpage],
 *       -1 terminated, a negative entry being a gap) has a register there.
 *   -3  highlight: invert the value column of row y.
 *   -4  press: numedit() a new value for the row's register within
 *       varrange()'s limits and write it back.  19 (heading) turns the tank
 *       with tnkturn(); 22/23 move it only if fldok() accepts the square and
 *       update 20/21 alongside, else the old value stays and beep(); 17 and
 *       25 at 100 or more also set register 61 once.
 * KEYMATCH is called only by 0xc124 (dlgproc): 0 matches nothing, 1..31 is
 * the key code + K_SPECIAL, '*' any key, '#' ` or Esc, '@' Return or LF,
 * anything else the letter case-blind.
 *
 * FLAGS: c068 -s -j; c168 the region's base WITHOUT -q, plus -@relzext -W
 * -1; as68 -j -k -q -r -m -g -c.  -W is for the (BYTE) -1 pushed to
 * tnkturn (oprot.c's reason too), -1 keeps keymatch's (BYTE) -1 return
 * unwidened under it.  numedit.c below it cannot take -W: see numedit.c.
 * COINED: varproc, keymatch, varrange (0xb8fa), varlist (0x31a9a), varpage
 * (0x39f0c), and numedit (0xb974).
 */
#include "portab.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "ctype.h"
#include "dialog.h"
#include "dlgtone.h"
#include "fillrec.h"
#include "fldok.h"
#include "invget.h"
#include "keyget.h"
#include "numedit.h"
#include "prntat.h"
#include "shwcode.h"
#include "tnkmov.h"
#include "tnkrec.h"
#include "tnkturn.h"
#include "txtprnt.h"
#include "unscale.h"
#include "varproc.h"
#include "varshow.h"

WORD
varproc(msg, y, x)
WORD msg, y, x;
{
	WORD i;
	WORD row;
	WORD col;
	WORD reg;
	WORD val;
	BYTE *p;

	if (msg == AM_HIT) {
		unscale(AT(14), AT_MID(8), y, x, &row, &col);
		row = row >> CHRSH;
		if (col >= 0 && col <= 65) {
			for (i = 0, p = varlist[varpage];
			    i < row && *p != VL_END; i++, p++)
				;
			if (*p >= 0)
				return (row);
		}
	} else if (msg == AM_MARK) {
		y = y << CHRSH;
		fillrec(AT(14) + y, AT_FAR(-20), AT(18) + y, AT_FAR(-8),
		    CLR_INVERT);
	} else if (msg == AM_RUN) {
		for (i = 0, p = varlist[varpage];
		    i < y && *p != VL_END; i++, p++)
			;
		y = AT(14) + y * CHR;
		if ((BYTE) (reg = *p) >= 0) {
		val = INVGet(curtank, reg);
		varrange(reg, &row, &col);
		if (numedit(y, AT_FAR(-20), &val, row, col)) {
			switch (reg) {
			case R_TANKDIR:
				tnkturn(curtank, val, (BYTE) -1);
				INVSet(curtank, reg, val);
				break;
			case R_TANKX:
			case R_TANKY:
				row = INVGet(curtank, R_TANKY);
				col = INVGet(curtank, R_TANKX);
				if (reg == R_TANKY)
					row = val;
				else
					col = val;
				if (fldok(row, col, curtank)) {
					tnkmov(curtank, row, col);
					INVSet(curtank, R_TANKY, row);
					INVSet(curtank, R_TANKDESTY, row);
					INVSet(curtank, R_TANKX, col);
					INVSet(curtank, R_TANKDESTX, col);
				} else {
					if (reg == R_TANKY)
						val = INVGet(curtank, R_TANKY);
					else
						val = INVGet(curtank, R_TANKX);
					beep();
				}
				break;
			case R_INTDAMAGE:
			case R_ARMORDAMAGE:
				if (val >= DMG_MAX
				    && !INVGet(curtank, R_ISDEAD))
					INVSet(curtank, R_ISDEAD, DEAD_HIT);
			default:
				INVSet(curtank, reg, val);
				break;
			}
		}
		prntat(y, AT_FAR(-20), TX_INVERSE, "%3d", val);
		}
	}
	return (0);
}

BYTE
keymatch(k, c)
WORD k, c;
{
	if (!k)
		return (0);
	if (k < ' ')
		return (c == k + K_SPECIAL);
	switch (k) {
	case DK_ANY:
		return ((BYTE) -1);
	case DK_ESC:
		return (c == '`' || c == 27);
	case DK_RETURN:
		return (c == 13 || c == 10);
	}
	return (tolower(k) == tolower(c));
}
