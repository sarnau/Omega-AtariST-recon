/*
 * 0x08786..0x08c82 (1276 bytes): the tank list, map-view and option menu
 * helpers of the screen built at 0x8000 (the screen itself, 0x7e88..0x8786,
 * is not in this file's range).  Nine link a6 frames, no strings.
 *
 *   0x08786  drwlist   232  paint the five-line tank list, invert curtank
 *   0x0886e  picktank   40  follow tank t, repaint the list and 0x84e4
 *   0x08896  tnkclik   246  dialog item proc: drag in the list (0x817c)
 *   0x0898c  lstscrl   176  slider proc for item 12: scroll by 1 or a page
 *   0x08a3c  optmenu   116  check marks of menu 2 items 5, 6, 7
 *   0x08ab0  tglopt7    32  menu 2/7
 *   0x08ad0  tglicon    64  menu 2/5: toggle option bit 128 (tank numbers)
 *   0x08b10  viewmap    60  menu 2/4: full map until a key
 *   0x08b4c  btlmenu   310  the screen's menu handler (called at 0x82bc)
 *
 * Every name here is COINED (tnkclik, not lstclik: teamsel.c has lstclik at
 * 0x26468), including lsttop 0x36772, prevtop 0x36776,
 * mnuopt6 0x36774, mnuopt7 0x36778, tnkicon 0x3677a and 0x7e88 is btlscr.c's
 * saveqry and 0x84e4 posedit.c's posinfo.  poscol 0x392ca is tnkdist.c's comment's name.
 *
 * FLAGS: base without -q, plus c168 -Q -K -W -X -@idxstore -@idxchar and
 * the NEW -@reldefer and -@muldivr; c068 -j; as68 -x -c.
 */
#include "portab.h"

EXTERN BOOLEAN saveqry();		/* 0x7e88 */
EXTERN VOID posinfo();			/* 0x84e4 */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN WORD kbchk();			/* 0x15732 */
EXTERN VOID abtwait();			/* 0x1575a */
EXTERN VOID optset();			/* 0x202f4 */
EXTERN VOID seltank();			/* 0x211ca */
EXTERN VOID drwdisp();			/* 0x2167c */
EXTERN VOID mapdraw();			/* 0x21dee */
EXTERN VOID mapblnk();			/* 0x22066 */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN WORD mnusel();			/* 0x2293a */
EXTERN VOID dokey();			/* 0x23832 */
EXTERN VOID hilite();			/* 0x23a28 */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID mourest();			/* 0x2b16c */
EXTERN VOID moudraw();			/* 0x2b886 */
EXTERN BYTE mouclik();			/* 0x2ba7e */
EXTERN VOID unscale();			/* 0x2c002 */
EXTERN WORD INVGet();			/* 0x2cdde */
EXTERN WORD abs();			/* 0x3080a */
EXTERN WORD max();			/* 0x30824 */
EXTERN WORD min();			/* 0x30840 */

EXTERN WORD lsttop;			/* 0x36772 */
EXTERN BYTE mnuopt6;			/* 0x36774 */
EXTERN WORD prevtop;			/* 0x36776 */
EXTERN BYTE mnuopt7;			/* 0x36778 */
EXTERN BYTE tnkicon;			/* 0x3677a */
EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN BYTE tanknam[][9];		/* 0x38f94 */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE curtank;			/* 0x390da */
EXTERN BYTE posrow[];			/* 0x392ba */
EXTERN BYTE poscol[];			/* 0x392ca */

VOID drwlist()
{
	WORD	i;

	fillrec(8069, 8086, 8094, 8150, 1);
	for (i = lsttop; i < min(lsttop + 5, numtank); i++)
		ctrtext(8069 + (i - lsttop) * 5, 8086, 68, 16, tanknam[i]);
	if (curtank >= lsttop && curtank < lsttop + 5)
		hilite(8069 + (curtank - lsttop) * 5, 8090, 56);
}

VOID picktank(t)
WORD t;
{
	seltank(t, (BYTE) -1);
	drwlist();
	posinfo();
}

VOID tnkclik(item, r, c)
WORD item;
WORD r;
WORD c;
{
	WORD	row;
	WORD	col;
	WORD	t;
	WORD	top;
	WORD	oldtop;

	do {
		unscale(8000, 8000, r, c, &row, &col);
		row += 8000;
		oldtop = lsttop;
		if (row < 8069) {
			lstscrl(12, -1);
			row = 8070;
		} else if (row > 8094) {
			lstscrl(12, 1);
			row = 8093;
		}
		top = lsttop;
		lsttop = oldtop;
		DLItem(12, 32, top);
		t = lsttop + (row - 8069 - 1) / 5;
		if (t != curtank && t < numtank)
			picktank(t);
	} while (!mouclik(&r, &c));
}

VOID lstscrl(item, delta)
WORD item;
WORD delta;
{
	WORD	top;

	top = lsttop;
	if (abs(delta) == 1)
		top += delta;
	else if (abs(delta) == 2)
		top += 5 * (delta / abs(delta));
	top = min(top, numtank - 5);
	top = max(top, 0);
	lsttop = top;
	if (lsttop != prevtop)
		drwlist();
	prevtop = lsttop;
}

VOID optmenu()
{
	mnuitem(2, 5, tnkicon ? 26 : 18);
	mnuitem(2, 6, mnuopt6 ? 18 : 26);
	mnuitem(2, 7, mnuopt7 ? 18 : 26);
}

VOID tglopt7()
{
	mnuopt7 = mnuopt7 == 0;
	optmenu();
}

VOID tglicon()
{
	tnkicon = tnkicon == 0;
	optset(128, tnkicon == 0);
	drwdisp();
	optmenu();
}

VOID viewmap()
{
	mourest();
	mapdraw();
	abtwait();
	while (!kbchk())
		mapblnk();
	abtwait();
	drwdisp();
	moudraw();
}

VOID btlmenu()
{
	WORD	i;
	WORD	m;
	WORD	key;

	m = mnusel();
	key = m & 0xff;
	switch (m >> 8) {
	case 1:
		dokey(key);
		break;
	case 2:
		switch (key) {
		case 1:
			if (saveqry()) {
				for (i = 0; i < numtank; i++) {
					posrow[i] = INVGet(i, 23);
					poscol[i] = INVGet(i, 22);
				}
			} else {
				for (i = 0; i < 15; i++)
					posrow[i] = 127;
			}
			nxtscr = 13;
			break;
		case 4:
			viewmap();
			break;
		case 5:
			tglicon();
			break;
		case 7:
			tglopt7();
			break;
		case 9:
			nxtscr = 2;
			break;
		}
		break;
	default:
		break;
	}
}
