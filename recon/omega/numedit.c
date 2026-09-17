/*
 * NUMEDIT.C - type a number into a dialog field, at 0x0b974..0x0bb34
 * (448 bytes) and 66 bytes of .data at 0x31f60: "%d%( %)" and then the
 * key switch's searched table.
 *
 *   0x0b974  numedit  448  edit *pval at y,x clamped to lo..hi
 *
 * Prints the value, blinks a cursor cell after its digits every 36 ticks
 * until a key is waiting, then: a digit appends (the first keystroke
 * replaces the old value), Backspace drops a digit, Return stores and
 * answers (BYTE) -1, Esc or ` answers 0.  Its only caller is varproc
 * (0xbb34).
 *
 * THE SWITCH has an empty `default: ;' -- the table's default offset is the
 * trailing bra of the switch body (0xbb0a), not the break label.
 *
 * FLAGS: c068 -s -c -B -L (-L extended to the -B table, see report); c168
 * the region's base plus -P; as68 -j -k -q -r -m -g -D.
 * NOT -W: under -W `while ((BYTE) -1)' gains an ext.w the original lacks,
 * while varproc.c above needs -W -- a flag conflict at 0xbb34.
 */
#include "portab.h"
#include "colours.h"
#include "coords.h"
#include "dialog.h"
#include "fillrec.h"
#include "kbd.h"
#include "keyget.h"
#include "moudraw.h"
#include "mouplot.h"
#include "numedit.h"
#include "prntat.h"
#include "timrd.h"
#include "tnkcur.h"
#include "txtprnt.h"

BYTE
numedit(y, x, pval, lo, hi)
WORD y, x;
WORD *pval;
WORD lo, hi;
{
	LONG t;
	WORD digits;
	WORD v;
	BYTE key;
	BYTE first;
	BYTE blink;
	BYTE avail;

	first = (BYTE) -1;
	t = 0L;
	blink = 0;
	mourest();
	v = *pval;
	v &= 0xff;
	while ((BYTE) -1) {
		digits = v >= 10 ? (v >= 100 ? 3 : 2) : 1;
		prntat(y, x, TX_NORMAL, "%d%( %)", v, 3 - digits);
		if (first)
			digits = 0;
		do {
			avail = kbd_stat();
			if (timrd() >= t || avail && blink) {
				fillrec(y, x + digits * CHR, y + CHR,
				    x + 1 + digits * CHR, CLR_INVERT);
				blink = blink == 0;
				t = timrd() + 36;
			}
		} while (!avail);
		switch (key = keyget()) {
		case '0': case '1': case '2': case '3': case '4':
		case '5': case '6': case '7': case '8': case '9':
			key -= '0';
			if (first)
				v = 0;
			v = v * 10 + key;
			if (v < lo)
				v = lo;
			if (v > hi)
				v = hi;
			break;
		case 8:
			if (first)
				v = 0;
			v = v / 10;
			break;
		case 13:
			*pval = v;
			moudraw();
			return ((BYTE) -1);
		case 27:
		case '`':
			moudraw();
			return (0);
		default:
			;
		}
		first = 0;
	}
}

