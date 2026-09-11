/*
 * NUMTNK.C - how many tanks the tank-file screen has to list, at 0x252e6.
 *
 * One function.  The roster lives in tanknam[15][9] at 0x38f94, eight
 * characters and a NUL each, with tkteams[15] at 0x3901b directly behind it
 * and numtank counting both.  Slot 0 is the employee's own tank -- the
 * "%s: %s" line at 0x1ea90 labels it "Employee Tank" when the index is zero
 * and "O.S.I. Tank" otherwise -- so this screen, which lists only the O.S.I.
 * tanks, works off tanknam[1] throughout: the panel draws tanknam[1][(top+i)*9]
 * at 0x25136, the hit test reads it at 0x2537e, and the routine at 0x25750
 * files a new name in the first free slot from 1 upward.
 *
 * The names are kept packed, so the first empty one is the count.  Four
 * callers want it: the scroll-range expression at 0x24b84 and the scroll
 * clamp at 0x25276, both of which show five lines at a time and so leave the
 * bar count-5 positions; 0x25526, which pulls cursel back to count-1; and
 * fixmenu() at 0x25e00, which greys the Select item once the count reaches
 * fourteen, the number of O.S.I. slots there are.
 *
 * The loop is one past the end: based at slot 1, i runs to 14 and so can
 * reach tanknam[15], which is tkteams[0].  It is the original's own
 * off-by-one -- the bound was written for the fifteen slots of the whole
 * roster -- and it only shows when all fourteen O.S.I. slots are full,
 * where a zero tkteams[0] still gives the right answer.  There is no return
 * on the fall-through path either: 0x2531c is unlk, rts with nothing loaded
 * into d0.
 *
 * Flags: the baseline alone.  The list is reached through othname, the
 * second of the two adjacent symbols -- deltank() needs both, since a
 * deletion shifts one row against the other -- so there is no +1 to fold and
 * the -9 an earlier reading of this function wanted is not needed.
 */
#include "portab.h"

EXTERN BYTE othname[][9];		/* 0x38f9d, the O.S.I. tanks this screen lists */


WORD numtnk()
{
	WORD i;

	for (i = 0; i < 15; i++)
		if (othname[i][0] == 0)
			return (i);
}
