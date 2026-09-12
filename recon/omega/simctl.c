/*
 * SIMCTL.C - three small pieces of battle control, at 0x1c700.
 *
 * setkey() is the keyboard hand-off: the main-screen key dispatcher at
 * 0x5750 tests isalpha(key) and calls this with tolower(key), and the
 * tank interpreter reads the letter back at 0x1afe6 and 0x1b018, where a
 * match clears it again.  Battle setup clears it at 0x1c44a.
 *
 * picktnk() is the bounds-checked form of seltank() that the same
 * dispatcher uses for the digit keys (0x5718), for [-]/[_]/keypad-minus
 * (0x57bc) and for [=]/[+]/keypad-plus (0x582c); each of those computes
 * an index off curtank and hands it here, so the range test belongs to
 * this routine rather than to its callers.  seltank()'s second argument
 * is the redraw flag: 0x1c454 passes 0 during battle setup, every other
 * site in the image passes (BYTE) -1.
 *
 * simover() is the end-of-battle test, called at 0x595c immediately
 * before the battle counter at 0x39134 is stepped.  The five words it
 * reads all live in the 48-byte status record that rdstat.c (0x1fffc)
 * reads as `simstat' and wrtstat() (0x1c944) writes back, so stalltm is
 * simstat[0] under another name -- the same numtank/simcpu aliasing that
 * namecheck.py's ALIAS set already carries for 0x38f90.
 *
 * tmlive[] is one word per side: 0x1c120 clears all three, 0x1c412
 * counts a tank into tmlive[team] as the battle is set up, 0x1c42e
 * counts a tank with no side into tmlive[0], and 0x186a0 takes one back
 * out when a tank dies.  So the battle ends when only one tank is left
 * alive, or the turn limit is reached, or -- with no free-for-all tanks
 * on the field -- either side has been wiped out.
 */
#include "portab.h"

EXTERN VOID seltank();			/* 0x211ca */

EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN WORD stalltm;			/* 0x392aa */
EXTERN WORD tmlive[];			/* 0x392ac */
EXTERN WORD numlive;			/* 0x392b2 */
EXTERN WORD delrow;			/* 0x392b4 */
EXTERN WORD delcol;			/* 0x392b6 */
EXTERN BYTE simkey;			/* 0x392b8 */

VOID setkey(c)
WORD c;
{
	simkey = c;
}

VOID picktnk(n)
WORD n;
{
	if (n >= 0 && n < numtank) {
		seltank(n, (BYTE) -1);
		delrow = delcol = 0;
	}
}

BOOLEAN simover()
{
	return (numlive <= 1 || stalltm >= 5120
		|| (tmlive[0] <= 0 && (tmlive[1] <= 0 || tmlive[2] <= 0)));
}
