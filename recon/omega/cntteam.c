/*
 * CNTTEAM.C - how many tanks belong to one team, at 0x26d8e.
 *
 * tkteams[] at 0x3901b carries the owning team of each of the numtank
 * entries, 0 meaning the pool of tanks in no team at all, so the count is a
 * straight walk.  The while loop with its own i++ is what the original has;
 * a for loop moves the increment above the test.
 *
 * Every part of the roster screen asks this: selupd() to decide which way
 * the action button points, tnkbutn() to check a team has room, and
 * lstdraw() to size the panel.
 */
#include "portab.h"

EXTERN BYTE numtank;			/* 0x38f90, entries in tkteams */
EXTERN BYTE tkteams[];			/* 0x3901b, the team owning each tank */

WORD cntteam(t)
WORD t;
{
	WORD i;
	WORD n;

	i = 0;
	n = 0;
	while (i < numtank) {
		if (tkteams[i] == t)
			n++;
		i++;
	}
	return (n);
}
