#include "portab.h"

/*
 * One of the three list panels at 0x348ea, fourteen bytes a row.  The three
 * rows are {9,15,8020,8084,36,60,0}, {7,7,8020,8012,28,60,0} and
 * {7,7,8065,8012,28,60,0} -- the Tanks panel and the two team panels.
 */
typedef struct {
	WORD	l_rows;				/* slots across; l_w is l_rows * 4 */
	WORD	l_max;				/* most entries the list may hold */
	WORD	l_x;				/* logical corner */
	WORD	l_y;
	WORD	l_w;				/* pixel size */
	WORD	l_h;
	WORD	l_top;				/* first entry shown */
} LIST;

EXTERN WORD cntteam();			/* 0x26d8e */
EXTERN VOID lstdraw();			/* 0x26164 */
EXTERN VOID lstclik();			/* 0x26468 */
EXTERN VOID selupd();			/* 0x26c42 */

EXTERN LIST lists[];			/* 0x348ea */
EXTERN BYTE tkteams[];			/* 0x3901b */
EXTERN WORD curteam;			/* 0x36fb4 */
EXTERN WORD dstteam;			/* 0x36fba */
EXTERN WORD curlist;			/* 0x390c6 */
EXTERN WORD cursel;			/* 0x390c8 */

VOID tnkbutn(b)
WORD b;
{
	WORD i;
	WORD n;

	switch (b) {
	case 0:
		if (cntteam(dstteam) < lists[dstteam].l_max) {
			for (i = n = 0; n <= cursel; i++)
				if (tkteams[i] == curlist)
					n++;
			tkteams[i - 1] = dstteam;
		}
		selupd();
		lstdraw(curteam);
		lstdraw(0);
		break;
	case 1:
		lstclik(curteam - 1 ? 7 : 8);
		selupd();
		break;
	case 2:
		for (i = 0; i < 15; i++)
			if (tkteams[i] == curteam)
				tkteams[i] = 0;
		cursel = 0;
		selupd();
		lstdraw(curteam);
		lstdraw(0);
		break;
	}
}
