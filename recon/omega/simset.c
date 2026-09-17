/*
 * SIMSET.C - the simulation setup screen, at 0x24baa.
 *
 * One function, 994 bytes, between the rts at 0x24ba8 and the frame at
 * 0x24f8c.  It is the sibling of teamsel.c one screen down: same shape --
 * TLoad, panels, mnubar, dlgnew/dlgadd varargs, then a dlgrun loop that ends
 * when the event handler writes a code into nxtscr.
 *
 * It is the screen with the four stacked panels Employee / Primary Tank /
 * Other Tanks / Battlefield.  The parameter is the reason the dispatcher
 * came here, and 2 means "new simulation": the 272 bytes from numtank
 * (0x38f90) through the end of tkteams are wiped before anything is drawn.
 *
 * The literal order in .data is the proof of the statement order: the eight
 * strings land at 0x34918, 0x34920, 0x3492a, 0x34938, 0x34944, 0x34950,
 * 0x34954 and 0x3495c, i.e. at string-pool offsets 0, 8, 0x12, 0x20, 0x2c,
 * 0x38, 0x3c and 0x44, which is exactly what this file emits.
 *
 * DATA.  The pool is preceded by the two roster-screen tables that open this
 * file's .data: lists[] at 0x348ea, the three 14-byte LIST rows teamsel.c
 * describes, and panes[] = {2, 1, 0} at 0x34914 (teamkey.c's COINED name).
 * They sit between dskok.c's "*.*" and the first string here, so the sim
 * setup file is the one that defines them; teamsel.c, lstdraw.c, tnkbutn.c
 * and teamkey.c read them through simset.h.  The fourth byte of panes is the pad in
 * front of the WORD-aligned strings.
 *
 * -W: setshow((BYTE) -1) keeps the ext.w that -b would otherwise drop, the
 * same flag teamsel.c and savesim.c need.  teamsel.c's -@pea is not wanted
 * here; adding it costs 18 words.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "ctrtext.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgpoll.h"
#include "fileact.h"
#include "fixmenu.h"
#include "fldbar.h"
#include "fldbutn.h"
#include "gtclear.h"
#include "lsttitl.h"
#include "menu.h"
#include "mnubar.h"
#include "omega.h"
#include "pnltitl.h"
#include "roster.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "setcat.h"
#include "simclik.h"
#include "simdraw.h"
#include "simmenu.h"
#include "simscrl.h"
#include "simset.h"
#include "string.h"
#include "tdraw.h"
#include "teamsel.h"
#include "tkslmax.h"
#include "tload.h"
#include "tmlist.h"
#include "tnkpane.h"
#include "tsave.h"
#include "user.h"

/*
 * The simulation screen's bss, 0x36fb4..0x36fbc, laid out here in the
 * image's order by c068 -G; rdsim.c through selupd.c read it through simset.h.
 */
WORD curteam;			/* 0x36fb4 -- the team being edited */
WORD curfld;			/* 0x36fb6 -- 9..11 */
WORD othtop;			/* 0x36fb8 -- first Other Tanks row shown */
WORD dstteam;			/* 0x36fba -- where the action button moves a tank to */

LIST lists[3] = {			/* 0x348ea */
	/* the tank pool, then teams 1 and 2 */
	{ TS_POOLROWS, NTANK, AT(20), AT(84), TS_POOLH, 60, 0 },
	{ TS_TEAMROWS, TS_TEAMROWS, AT(20), AT(12), TS_TEAMH, 60, 0 },
	{ TS_TEAMROWS, TS_TEAMROWS, AT(65), AT(12), TS_TEAMH, 60, 0 }
};

BYTE panes[] = { 2, 1, 0 };		/* 0x34914 -- pane -> list */

WORD simset(n)
WORD n;
{
	WORD	i;

	if (n == SCR_MAIN)
		memset(&simcpu.numtank, sizeof(simcpu), 0);
	TLoad(DISK_OPS, "simulat", TG_SCREEN);
	setshow(0);
	Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
	Tdraw(AT(0), AT(0), TG_SCREEN, TL_BACKDROP);
	Tdraw(AT(40), AT(8), TG_ALWAYS, AL_FIELD);
	Tdraw(AT(90), AT(8), TG_ALWAYS, AL_FIELD);
	Tdraw(AT(13), AT(84), TG_ALWAYS, AL_FIELD);
	pnltitl(AT(10), AT(8), 60, "Employee");
	pnltitl(AT(31), AT(8), 60, "Primary Tank");
	pnltitl(AT(48), AT(8), 60, "Other Tanks");
	pnltitl(AT(81), AT(8), 60, "Battlefield");
	mnubar(2, MNU_DESK, MNU_SETUP);
	fixmenu();
	dlgnew();
	dlgadd(DI_PROC, dlgnul, DS_EXIT,
	       DI_PROC, tnkinfo,
	       DI_KEY, dlgkey, DA_END);
	tnkpane(AT(20), AT(84), AT(65), AT(96), AT(34), AT(148),
	    AT(29), AT(88), 6, SS_PANE);
	DLItem(SS_FILES, DA_CALL, simclik);
	dlgadd(DI_BUTTON, AT(75), AT(92), 0L, DA_CALL, fldbutn, DS_ALT,
	       DA_COLOR, INK_LABEL,
	       DI_BUTTON, AT(84), AT(92), 0L, DA_CALL, fldbutn, DS_ALT,
	       DA_COLOR, INK_LABEL,
	       DI_AREA, AT(31), AT(8), SS_FIELDH, SS_FIELDW, DA_CALL, setcat,
	       DA_END);
	dlgadd(DI_AREA, AT(48), AT(8), SS_FIELDH, SS_FIELDW, DA_CALL, setcat,
	       DI_AREA, AT(81), AT(8), SS_FIELDH, SS_FIELDW, DA_CALL, setcat,
	       DI_AREA, AT(57), AT(8), SS_TANKSH, SS_TANKSW, DA_CALL, simclik,
	       DI_PROC, tmlist, DA_POS, AT(62), AT(72), DA_H, SS_BARLEN,
	       DA_W, tkslmax(), DA_VAR, &othtop, DA_CALL, simscrl, DA_END);
	ctrtext(AT(19), AT(8), 60, INK_TEXT, usrrec.ur_name);
	ctrtext(AT(23), AT(8), 60, INK_TEXT, "%s", gtclear());
	for (i = SS_PRIMARY; i <= SS_FIELD; i++)
		simdraw(i);
	curfld = SS_PRIMARY;
	fldbar(SS_PRIMARY);
	lsttitl(SS_PRIMARY);
	curlist = SS_FILES;
	cursel = 0;
	DLItem(SS_SELECT, DA_TEXT, "Select");
	DLItem(SS_CATEGORY, DA_TEXT, "Category");
	dlgdraw(0);
	scrflip();
	setshow((BYTE) -1);
	nxtscr = NX_STAY;
	while (!nxtscr) {
		dlgrun(0L, 0L);
		simmenu();
	}
	Tfree(TG_SCREEN);
	return (nxtscr);
}
