/*
 * DELTANK.C - drop one tank from the simulation's roster, at 0x2586a.
 *
 * The sim setup screen holds a fifteen slot roster: slot 0 is the "Primary
 * Tank" field and slots 1..14 are the "Other Tanks" list, five lines of it
 * visible at a time.  The roster is tanknam at 0x38f94, and the list is the
 * same table from slot 1 on, (&tanknam[1])[i], based at 0x38f9d -- one row
 * apart from tanknam[i], which is exactly the shift a deletion needs.
 * Everything that walks the roster alongside tkteams[] (lstdraw at 0x2626a,
 * the name allocator at 0x25798) indexes tanknam; everything that only means
 * the list on this screen (0x25134's five drawn rows, 0x252f8's count,
 * 0x2537c's hit test) indexes from slot 1.
 *
 * n is a tanknam index.  0x256da, the list's delete button, passes
 * cursel + 1, so the row that goes is list row cursel: each name above it
 * moves down one slot, the vacated last slot is emptied, and numtank drops.
 * If that leaves the list with nothing in it the screen is sent back to item
 * 6, the Primary Tank field, with no mouse position; a highlight that has
 * fallen off the end of the list is pulled back one line; and item 13, the
 * list's scroll bar, is given the number of positions the shortened list
 * needs.  Nothing here touches tkteams[] -- this screen does not have teams.
 *
 * Flags: the baseline plus -9, which folds the list's +9 into the lea.
 * as68's -m is inert here, the one backward branch being short either way.
 */
#include "portab.h"
#include "commons.h"
#include "deltank.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "simclik.h"
#include "simset.h"
#include "string.h"
#include "tkslmax.h"

VOID deltank(n)
WORD n;
{
	WORD i;

	for (i = n; i < NTANK - 1; i++)
		strcpy(simcpu.tanknam[i], (&simcpu.tanknam[1])[i]);
	simcpu.tanknam[NTANK - 1][0] = 0;
	simcpu.numtank--;
	if (simcpu.tanknam[1][0] == 0)
		simclik(SS_FILES, -1);
	if ((&simcpu.tanknam[1])[cursel][0] == 0)
		cursel--;
	DLItem(SS_SCROLL, DA_W, tkslmax());
}
