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
 * the key code + 256, '*' any key, '#' ` or Esc, '@' Return or LF, anything
 * else the letter case-blind.
 *
 * FLAGS: c068 -s -j; c168 the region's base WITHOUT -q, plus -@relzext -W
 * -1; as68 -j -k -q -r -m -g -c.  -W is for the (BYTE) -1 pushed to
 * tnkturn (oprot.c's reason too), -1 keeps keymatch's (BYTE) -1 return
 * unwidened under it.  numedit.c below it cannot take -W: see numedit.c.
 * COINED: varproc, keymatch, varrange (0xb8fa), varlist (0x31a9a), varpage
 * (0x39f0c), and numedit (0xb974).
 */
#include "portab.h"

EXTERN VOID varrange();			/* 0xb8fa */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID tnkturn();			/* 0x20ff0 */
EXTERN VOID tnkmov();			/* 0x2124a */
EXTERN BYTE fldok();			/* 0x21904 */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID unscale();			/* 0x2c002 */
EXTERN WORD INVGet();			/* 0x2cdde */
EXTERN VOID INVSet();			/* 0x2ce54 */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN WORD tolower();			/* 0x2f46e */
EXTERN BYTE *varlist[];			/* 0x31a9a */
EXTERN BYTE curtank;			/* 0x390da */
EXTERN WORD varpage;			/* 0x39f0c */

EXTERN BYTE numedit();			/* 0xb974 */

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

	if (msg == -2) {
		unscale(8014, 12008, y, x, &row, &col);
		row = row >> 2;
		if (col >= 0 && col <= 65) {
			for (i = 0, p = varlist[varpage]; i < row && *p != -1; i++, p++)
				;
			if (*p >= 0)
				return (row);
		}
	} else if (msg == -3) {
		y = y << 2;
		fillrec(8014 + y, 9980, 8018 + y, 9992, 129);
	} else if (msg == -4) {
		for (i = 0, p = varlist[varpage]; i < y && *p != -1; i++, p++)
			;
		y = 8014 + y * 4;
		if ((BYTE) (reg = *p) >= 0) {
		val = INVGet(curtank, reg);
		varrange(reg, &row, &col);
		if (numedit(y, 9980, &val, row, col)) {
			switch (reg) {
			case 19:
				tnkturn(curtank, val, (BYTE) -1);
				INVSet(curtank, reg, val);
				break;
			case 22:
			case 23:
				row = INVGet(curtank, 23);
				col = INVGet(curtank, 22);
				if (reg == 23)
					row = val;
				else
					col = val;
				if (fldok(row, col, curtank)) {
					tnkmov(curtank, row, col);
					INVSet(curtank, 23, row);
					INVSet(curtank, 21, row);
					INVSet(curtank, 22, col);
					INVSet(curtank, 20, col);
				} else {
					if (reg == 23)
						val = INVGet(curtank, 23);
					else
						val = INVGet(curtank, 22);
					beep();
				}
				break;
			case 17:
			case 25:
				if (val >= 100 && !INVGet(curtank, 61))
					INVSet(curtank, 61, 1);
			default:
				INVSet(curtank, reg, val);
				break;
			}
		}
		prntat(y, 9980, -2, "%3d", val);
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
	if (k < 32)
		return (c == k + 256);
	switch (k) {
	case '*':
		return ((BYTE) -1);
	case '#':
		return (c == '`' || c == 27);
	case '@':
		return (c == 13 || c == 10);
	}
	return (tolower(k) == tolower(c));
}
