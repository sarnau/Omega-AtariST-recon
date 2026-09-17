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
#include "btllist.h"
#include "btlscr.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "ctrtext.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "dokey.h"
#include "drwdisp.h"
#include "fillrec.h"
#include "hilite.h"
#include "invget.h"
#include "kbwait.h"
#include "mapblnk.h"
#include "mapdraw.h"
#include "menu.h"
#include "mnuitem.h"
#include "mnusel.h"
#include "mouclik.h"
#include "moudraw.h"
#include "mouplot.h"
#include "optset.h"
#include "runsim.h"
#include "seltank.h"
#include "slider.h"
#include "stdlib.h"
#include "tnkrec.h"
#include "unscale.h"

VOID drwlist()
{
	WORD	i;

	fillrec(AT(69), AT(86), AT(94), AT(150), CLR_WHITE);
	for (i = lsttop; i < min(lsttop + BS_NROWS, simcpu.numtank); i++)
		ctrtext(AT(69) + (i - lsttop) * BS_ROWH, AT(86), 68, INK_TEXT,
		    simcpu.tanknam[i]);
	if (curtank >= lsttop && curtank < lsttop + BS_NROWS)
		hilite(AT(69) + (curtank - lsttop) * BS_ROWH, AT(90), 56);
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
		unscale(AT(0), AT(0), r, c, &row, &col);
		row += AT(0);
		oldtop = lsttop;
		if (row < AT(69)) {
			lstscrl(BS_SCROLL, SL_BACK);
			row = AT(70);
		} else if (row > AT(94)) {
			lstscrl(BS_SCROLL, SL_FWD);
			row = AT(93);
		}
		top = lsttop;
		lsttop = oldtop;
		DLItem(BS_SCROLL, DA_VALUE, top);
		t = lsttop + (row - AT(69) - 1) / BS_ROWH;
		if (t != curtank && t < simcpu.numtank)
			picktank(t);
	} while (!mouclik(&r, &c));
}

VOID lstscrl(item, delta)
WORD item;
WORD delta;
{
	WORD	top;

	top = lsttop;
	if (abs(delta) == SL_FWD)
		top += delta;
	else if (abs(delta) == SL_PAGEFWD)
		top += BS_NROWS * (delta / abs(delta));
	top = min(top, simcpu.numtank - BS_NROWS);
	top = max(top, 0);
	lsttop = top;
	if (lsttop != prevtop)
		drwlist();
	prevtop = lsttop;
}

VOID optmenu()
{
	mnuitem(RS_MENU, SN_NUMBERS, tnkicon ? MA_UNCHECK : MA_CHECK);
	mnuitem(RS_MENU, SN_GRAPHICS, mnuopt6 ? MA_CHECK : MA_UNCHECK);
	mnuitem(RS_MENU, SN_SOUND, mnuopt7 ? MA_CHECK : MA_UNCHECK);
}

VOID tglopt7()
{
	mnuopt7 = mnuopt7 == 0;
	optmenu();
}

VOID tglicon()
{
	tnkicon = tnkicon == 0;
	optset(OPT_NUMBERS, tnkicon == 0);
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
	case MB_DESK:
		dokey(key);
		break;
	case RS_MENU:
		switch (key) {
		case SN_RESTART:
			if (saveqry()) {
				for (i = 0; i < simcpu.numtank; i++) {
					simstat.posrow[i] = INVGet(i, R_TANKY);
					simstat.poscol[i] = INVGet(i, R_TANKX);
				}
			} else {
				for (i = 0; i < NTANK; i++)
					simstat.posrow[i] = POS_NONE;
			}
			nxtscr = SCR_SIM;
			break;
		case SN_SATVIEW:
			viewmap();
			break;
		case SN_NUMBERS:
			tglicon();
			break;
		case SN_SOUND:
			tglopt7();
			break;
		case SN_EXIT:
			nxtscr = SCR_MAIN;
			break;
		}
		break;
	default:
		break;
	}
}
