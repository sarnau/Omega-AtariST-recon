/*
 * TEAMSEL.C - the team / tank selection screen, at 0x25e32.
 *
 * One function, 818 bytes, between the rts at 0x25e30 and the frame at
 * 0x26164.  It is reached from the screen dispatcher's jump table at
 * 0x2c6a4, which pushes a word and stores d0 -- every arm of that table has
 * the same shape -- so the parameter is declared and never used.
 *
 * It loads the "team" resource group, paints the three panels, builds the
 * menu and the dialog item list, then sits in the event loop until the
 * handler at 0x26fe6 writes a non-zero code into nxtscr.
 *
 * -W: setshow((BYTE) -1) keeps the ext.w that -b would otherwise drop.  This
 * is the same flag savesim.c needs for its fileact(..., (BYTE) -1).
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "fileact.h"
#include "lstdraw.h"
#include "menu.h"
#include "mnubar.h"
#include "mnuitem.h"
#include "pnltitl.h"
#include "roster.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "selupd.h"
#include "simset.h"
#include "tdraw.h"
#include "teamkey.h"
#include "teamsel.h"
#include "tload.h"
#include "tmlist.h"
#include "tnkbutn.h"
#include "tsave.h"

WORD teamsel(n)
WORD n;
{
	WORD	i;

	TLoad(DISK_OPS, "team", TG_SCREEN);
	setshow(0);
	Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
	Tdraw(AT(0), AT(0), TG_SCREEN, TL_BACKDROP);
	pnltitl(AT(11), AT(12), 60, "Team 1");
	pnltitl(AT(56), AT(12), 60, "Team 2");
	pnltitl(AT(11), AT(84), 60, "Tanks");
	mnubar(2, MNU_DESK, MNU_SETUP);
	scrflip();
	setshow((BYTE) -1);
	mnuitem(MB_SETUP, STP_TEAMS, MA_DISABLE);
	mnuitem(MB_SETUP, STP_LOAD, MA_DISABLE);
	if (simcpu.fldname[0] == 0) {
		mnuitem(MB_SETUP, STP_POSITION, MA_DISABLE);
		mnuitem(MB_SETUP, STP_SAVE, MA_DISABLE);
	}
	dlgnew();
	dlgadd(DI_BUTTON, AT(67), AT(88), "Select Tank", DA_CALL, tnkbutn,
	       DS_ALT, DA_COLOR, INK_LABEL,
	       DI_BUTTON, AT(76), AT(88), "Switch Team", DA_CALL, tnkbutn,
	       DS_ALT, DA_COLOR, INK_LABEL,
	       DI_BUTTON, AT(85), AT(88), "Init Team", DA_CALL, tnkbutn,
	       DS_ALT, DA_COLOR, INK_LABEL,
	       DI_PROC, tmlist, DA_POS, AT(25), AT(148), DA_H, TS_BARLEN,
	       DA_W, 1, DA_VAR, &lists[0].l_top, DA_CALL, tkscrol, DA_END);
	dlgadd(DI_AREA, AT(20), AT(84), TS_POOLH, TS_LISTW, DA_CALL, lstclik,
	       DI_AREA, AT(20), AT(12), TS_TEAMH, TS_LISTW, DA_CALL, lstclik,
	       DI_AREA, AT(65), AT(12), TS_TEAMH, TS_LISTW, DA_CALL, lstclik,
	       DI_AREA, AT(11), AT(12), TS_TITLEH, TS_TITLEW, DA_CALL, lstclik,
	       DI_AREA, AT(56), AT(12), TS_TITLEH, TS_TITLEW, DA_CALL, lstclik,
	       DI_PROC, dlgnul, DS_EXIT,
	       DI_PROC, tnkinfo,
	       DI_KEY, listkey, DA_END);
	curlist = 0;
	cursel = 0;
	for (i = 0; i <= 2; i++)
		lstdraw(i);
	curteam = TEAM_1;
	selbar(1);
	selupd();
	nxtscr = NX_STAY;
	while (!nxtscr) {
		dlgrun(0L, 0L);
		simevnt();
	}
	Tfree(TG_SCREEN);
	return (nxtscr);
}
