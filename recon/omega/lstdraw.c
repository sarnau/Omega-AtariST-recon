/*
 * LSTDRAW.C - the roster screen's three tank lists, at 0x26164..0x26afe.
 *
 * Four functions, all named already by teamsel.c, which hands lstclik and
 * tkscrol to the dialog and calls lstdraw and selbar itself:
 *
 *   lstdraw  0x26164  paint one list panel: a 4-unit slot per tank in the
 *                     window, the rest blanked, "<None>" when it is empty,
 *                     and the highlight bar if the selection is showing
 *   lstclik  0x26468  click handler for dialog items 4..8.  7 and 8 are the
 *                     "Team 1"/"Team 2" captions and switch the team being
 *                     edited; 4..6 are the three lists and track the mouse
 *                     until the button is let go.  Bit 7 of the item number
 *                     means "one pass only".  A click on the selected line
 *                     presses the action button (tnkbutn(0)).
 *   tkscrol  0x26a00  the pool list's scroll bar: +-2 is a page of nine,
 *                     the top is clamped, TRUE when it moved without hitting
 *                     an end
 *   selbar   0x26aba  mark the caption of team 1 or team 2
 *
 * lists[] is the 14-byte LIST table at 0x348ea -- see teamsel.c.  It is
 * initialised data that lies in front of the sim setup screen's strings, so
 * it is not defined here.
 *
 * Flags: -@idxreg -@bopidx -@idxstore for the lists[t].field loads, adds and
 * stores; -@right -@rightnr -@relvh -M for the element-first relationals;
 * -@fold1, -@eqopadr, -Q (the ?: handed to lstclik), and -@rightsa (new):
 * `(lx >> 2) + lists[t].l_top' loads the element into d1 before the shift.
 * as68 -c keeps selbar's two branches across case labels word-sized.
 */
#include "portab.h"

EXTERN VOID DLItem();			/* 0xd890 -- send a message to a dialog item */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID selmark();			/* 0x239c6 */
EXTERN VOID hilite();			/* 0x23a28 */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID tnkbutn();			/* 0x26afe */
EXTERN VOID selupd();			/* 0x26c42 */
EXTERN WORD cntteam();			/* 0x26d8e */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN BYTE mouclik();			/* 0x2ba7e */
EXTERN VOID unscale();			/* 0x2c002 */
EXTERN WORD min();			/* 0x30840 */

typedef struct {
	WORD	l_rows;
	WORD	l_max;
	WORD	l_x;
	WORD	l_y;
	WORD	l_w;
	WORD	l_h;
	WORD	l_top;
} LIST;

EXTERN LIST lists[];			/* 0x348ea */
EXTERN WORD curteam;			/* 0x36fb4 */
EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN BYTE tanknam[][9];		/* 0x38f94 */
EXTERN BYTE tkteams[];			/* 0x3901b */
EXTERN WORD curlist;			/* 0x390c6 */
EXTERN WORD cursel;			/* 0x390c8 */

VOID lstdraw(t)
WORD t;
{
	WORD i;
	WORD n;
	WORD k;

	for (i = k = n = 0; i < numtank; i++)
		if (tkteams[i] == t) {
			n++;
			if (n > lists[t].l_top &&
			    n <= lists[t].l_top + lists[t].l_rows) {
				fillrec(lists[t].l_x + k * 4, lists[t].l_y,
					lists[t].l_x + k * 4 + 4,
					lists[t].l_y + lists[t].l_h, 1);
				prntat(lists[t].l_x + k * 4, lists[t].l_y, 16,
				       tanknam[i]);
				k++;
			}
		}
	fillrec(lists[t].l_x + k * 4, lists[t].l_y,
		lists[t].l_x + lists[t].l_w, lists[t].l_y + lists[t].l_h, 1);
	if (k == 0)
		ctrtext(lists[t].l_x + k * 4, lists[t].l_y, lists[t].l_h, 16, "<None>");
	else if (curlist == t && cursel >= lists[t].l_top &&
		 cursel < lists[t].l_top + 9)
		hilite(lists[t].l_x + (cursel - lists[t].l_top) * 4,
		       lists[t].l_y + 2, lists[t].l_h - 8);
}

VOID lstclik(b, x, y)
WORD b;
WORD x;
WORD y;
{
	WORD lx;
	WORD ly;
	WORD t;
	WORD s;
	WORD f;
	WORD o;
	WORD k;

	if (b >= 128) {
		b &= 127;
		f = -1;
	} else
		f = 0;
	switch (b) {
	case 7:
	case 8:
		t = b - 7 + 1;
		if (curlist != 0 && curlist != t) {
			curlist = 0;
			cursel = 0;
			lstdraw(curteam);
			lstdraw(0);
		}
		selbar(curteam);
		curteam = t;
		selbar(curteam);
		break;
	case 4:
	case 5:
	case 6:
		t = b - 4;
		unscale(lists[t].l_x, lists[t].l_y, x, y, &lx, &ly);
		if (cntteam(t) > lx >> 2) {
			if (cursel >= lists[curlist].l_top &&
			    cursel < lists[curlist].l_top + lists[curlist].l_rows)
				hilite(lists[curlist].l_x + (cursel - lists[curlist].l_top) * 4,
				       lists[curlist].l_y + 2, lists[curlist].l_h - 8);
			curlist = t;
			if (t != 0 && t != curteam)
				lstclik(t - 1 ? 8 : 7);
			s = (lx >> 2) + lists[t].l_top;
			if (cursel == s)
				tnkbutn(0);
			else {
				cursel = s;
				hilite(lists[t].l_x + (cursel - lists[t].l_top) * 4,
				       lists[t].l_y + 2, lists[t].l_h - 8);
			}
			while (!mouclik(&x, &y) && !f && curlist == t) {
				unscale(lists[t].l_x, lists[t].l_y, x, y, &lx, &ly);
				s = (lx >> 2) + lists[t].l_top;
				o = lists[t].l_top;
				if (lx < 0) {
					if (b == 4)
						tkscrol(4, -1);
					s = lists[t].l_top;
				} else if (lx > (lists[t].l_rows - 1) * 4) {
					if (b == 4)
						tkscrol(4, 1);
					s = lists[t].l_top + lists[t].l_rows - 1;
				}
				if (b == 4) {
					k = lists[t].l_top;
					lists[t].l_top = o;
					DLItem(3, 32, k);
				}
				s = min(s, cntteam(t) - 1);
				if (s != cursel) {
					if (cursel >= lists[curlist].l_top &&
					    cursel < lists[curlist].l_top + lists[curlist].l_rows)
						hilite(lists[curlist].l_x + (cursel - lists[curlist].l_top) * 4,
						       lists[curlist].l_y + 2, lists[curlist].l_h - 8);
					cursel = s;
					hilite(lists[curlist].l_x + (cursel - lists[curlist].l_top) * 4,
					       lists[curlist].l_y + 2, lists[curlist].l_h - 8);
				}
			}
		}
		break;
	}
	selupd();
}

WORD tkscrol(n, d)
WORD n;
WORD d;
{
	WORD r;

	r = -1;
	if (d == 2)
		d = 9;
	else if (d == -2)
		d = -9;
	if (lists[0].l_top + d > cntteam(0) - 9) {
		d = cntteam(0) - 9 - lists[0].l_top;
		r = 0;
	}
	if (lists[0].l_top + d < 0) {
		d = -lists[0].l_top;
		r = 0;
	}
	lists[0].l_top += d;
	if (r)
		lstdraw(0);
	return (r);
}

VOID selbar(t)
WORD t;
{
	WORD x;

	switch (t) {
	case 1:
		x = 8011;
		break;
	case 2:
		x = 8056;
		break;
	}
	selmark(x, 8012, 60);
}
