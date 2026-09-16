/*
 * SIMSCRL.C - the Other Tanks scroll bar's callback, at 0x2524e.
 *
 * The sim setup screen (0x24b40..0x25b5c, the one with "Primary Tank",
 * "Other Tanks" and "Battlefield") shows five of the simulation's other
 * tanks at a time; othtop is the first one shown.  The bar is registered at
 * 0x24dd0 with sl_func = this function and sl_val = &othtop, so sldhit()
 * calls it as (id, step) -- step is +-1 for an arrow and +-2 for a page.
 * The id is not looked at: the screen has only this one bar, and the two
 * direct callers at 0x254ca/0x254ec and 0x25bb2/0x25bdc pass a constant 12.
 *
 * A page is a screenful, so +-2 becomes +-5.  The step is then clamped
 * against the ends -- numtnk() counts the named tanks, and numtnk() - 5 is
 * the last legal top, the same expression the bar's sl_max at 0x24b84 is
 * built from.  ok says the step survived both clamps; a step that had to be
 * cut short returns FALSE, which is what stops the arrow auto-repeat in the
 * two key handlers, and only an uncut step repaints the panel.
 *
 * Flags: the baseline plus -c, so the one BYTE local sits at -1 rather than
 * being rounded up to a word; -M, so `othtop + step < 0` reloads and tests
 * instead of branching on the add's own flags; and -1, so the char return is
 * the byte the load left in d0 with no ext.w after it.
 */
#include "portab.h"

EXTERN WORD numtnk();			/* 0x252e6 -- how many tanks the sim list holds */
EXTERN VOID simdraw();			/* 0x25022 -- repaint one panel of the sim screen */

EXTERN WORD othtop;			/* 0x36fb8 -- first entry the Other Tanks panel shows */

BYTE simscrl(id, step)
WORD id;
WORD step;
{
	BYTE ok;

	ok = -1;
	if (step == 2)
		step = 5;
	else if (step == -2)
		step = -5;
	if (othtop + step > numtnk() - 5) {
		step = numtnk() - 5 - othtop;
		ok = 0;
	}
	if (othtop + step < 0) {
		step = -othtop;
		ok = 0;
	}
	othtop += step;
	if (ok)
		simdraw(10);
	return (ok);
}
