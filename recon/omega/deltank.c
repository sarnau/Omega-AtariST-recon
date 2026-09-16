/*
 * DELTANK.C - drop one tank from the simulation's roster, at 0x2586a.
 *
 * The sim setup screen holds a fifteen slot roster: slot 0 is the "Primary
 * Tank" field and slots 1..14 are the "Other Tanks" list, five lines of it
 * visible at a time.  The two names the roster is reached by are adjacent in
 * BSS -- tanknam at 0x38f94 is the whole table, othname at 0x38f9d is the
 * same storage from slot 1 on -- so othname[i] and tanknam[i] are one row
 * apart, which is exactly the shift a deletion needs.  Everything that walks
 * the roster alongside tkteams[] (lstdraw at 0x2626a, the name allocator at
 * 0x25798) indexes tanknam; everything that only means the list on this
 * screen (0x25134's five drawn rows, 0x252f8's count, 0x2537c's hit test)
 * indexes othname.
 *
 * n is a tanknam index.  0x256da, the list's delete button, passes
 * cursel + 1, so the row that goes is othname[cursel]: each name above it
 * moves down one slot, the vacated last slot is emptied, and numtank drops.
 * If that leaves the list with nothing in it the screen is sent back to item
 * 6, the Primary Tank field, with no mouse position; a highlight that has
 * fallen off the end of the list is pulled back one line; and item 13, the
 * list's scroll bar, is given the number of positions the shortened list
 * needs.  Nothing here touches tkteams[] -- this screen does not have teams.
 *
 * Flags: the baseline alone.  as68's -m is inert here, the one backward
 * branch being short either way.
 */
#include "portab.h"

EXTERN VOID DLItem();			/* 0x0d890 -- send a message to a dialog item */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID simclik();			/* 0x25320, make a dialog item current */
EXTERN WORD tkslmax();			/* 0x24b84, scroll positions for the list */

EXTERN BYTE tanknam[][9];		/* 0x38f94, the roster, [0] the primary */
EXTERN BYTE othname[][9];		/* 0x38f9d, the same rows from [1] on */
EXTERN BYTE numtank;			/* 0x38f90, entries in the roster */
EXTERN WORD cursel;			/* 0x390c8, the highlighted line */

VOID deltank(n)
WORD n;
{
	WORD i;

	for (i = n; i < 14; i++)
		strcpy(tanknam[i], othname[i]);
	othname[13][0] = 0;
	numtank--;
	if (othname[0][0] == 0)
		simclik(6, -1);
	if (othname[cursel][0] == 0)
		cursel--;
	DLItem(13, 36, tkslmax());
}
