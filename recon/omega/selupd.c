/*
 * SELUPD.C - refresh the tank-selection dialog's controls, at 0x26c42.
 *
 * One function.  The roster screen shows one list at a time: curlist says
 * which squad's tanks are in it, 0 being the pool of tanks belonging to no
 * squad, and cursel is the highlighted line.  Every button that changes
 * either of those calls here afterwards (0x26126, 0x269f6, 0x26b7e, 0x26bbe,
 * 0x26c06), and here is where the dialog is made to agree with them again.
 *
 * A list that has gone empty falls back to the pool.  The action button is
 * then labelled for the direction the list implies -- from the pool a tank is
 * selected into the open squad, from a squad it is de-selected back to the
 * pool -- and dstteam, which the button handler reads, is set to the squad the
 * tank would land in.  The button is greyed only on the selecting side, and
 * only when there is nothing to take or nowhere to put it: a squad holds
 * seven.  Item 2, whatever empties the open squad, is greyed while that squad
 * is empty.  Then the highlight is pulled back inside the list, and item 3,
 * the scroll bar, is given the number of positions the pool needs for a nine
 * line window.
 *
 * Flags: the baseline plus -K, for the cmpi against 7; -M, for the tst that
 * reloads the scroll count before the ordered branch; and -Q, because the ?:
 * handed to DLItem is worked out in a register and pushed once.
 */
#include "portab.h"

EXTERN VOID DLItem();			/* 0x0d890 -- send a message to a dialog item */
EXTERN WORD cntteam();			/* 0x26d8e, tanks belonging to a team */

EXTERN WORD curlist;			/* 0x390c6, the list shown; 0 = pool */
EXTERN WORD cursel;			/* 0x390c8, the highlighted line in it */
EXTERN WORD curteam;			/* 0x36fb4, the team being edited */
EXTERN WORD dstteam;				/* 0x36fba -- where the action button moves a tank to */

VOID selupd()
{
	WORD n;

	if (cntteam(curlist) == 0) {
		curlist = 0;
		cursel = 0;
	}
	if (curlist == 0) {
		DLItem(0, 39, "Select Tank");
		dstteam = curteam;
	} else {
		DLItem(0, 39, "De-Select Tank");
		dstteam = 0;
	}
	if (curlist == 0 && (cntteam(0) == 0 || cntteam(dstteam) == 7))
		DLItem(0, 16);
	else
		DLItem(0, 24);
	if (cntteam(curteam) == 0)
		DLItem(2, 16);
	else
		DLItem(2, 24);
	n = cntteam(curlist);
	if (cursel > n - 1)
		cursel = n - 1;
	DLItem(3, 36, cntteam(0) - 9 > 0 ? cntteam(0) - 9 + 1 : 1);
}
