/*
 * AUTHSCR.C - the Authorize / Verify screens, at 0x00074..0x00722 (1710
 * bytes), and their 96 bytes of .data at 0x30b9c..0x30bfb ("mainscr" ..
 * "SYM").  The first C code after crunts1.s.
 *
 *   0x00074  authmnu  152  the screens' menu-bar handler (also polled by
 *                          preserr's wait loop at 0x7dc)
 *   0x0010c  authvfy 1266  the screen body: load, compile, write, dialog loop
 *   0x005fe  authscr   28  screen 10 (menucmd's design menu, item 7):
 *                          authvfy(n, (BYTE) -1) -- "Authorizing"
 *   0x0061a  vrfyscr   22  screen 16 (menucmd's capsule menu, item 5):
 *                          authvfy(n, 0) -- "Verifying"
 *   0x00630  crdchk   242  crdok.c's budget test on the design record
 *                          (cybpart/cybspcl), printing BTX errors 17 and 20
 *
 * authvfy loads SYNTAX.DAT through rdsyntx, runs the parser once per visit
 * (parsprg), and when authorizing writes <name>.TNK (wrttnk) and, if that
 * worked, <name>.SYM (wrtsym).  BTX messages 15/16, 18/19 and 22/23 are
 * picked by `k + save', save being normalised to 0 or 1 first.
 *
 * NAMES.  COINED: authmnu, authvfy, authscr, vrfyscr, crdchk (from the
 * "Authorizing"/"Verifying" captions and crdok.c).  PROVISIONAL externs,
 * other agents' targets: parsprg 0x884 (Ghidra: "parser"), rdsyntx 0x9f6,
 * wrttnk 0xa76, wrtsym 0x2d88a (Ghidra: the .SYM writer), pcontfl 0x3648a
 * (the flag pcontin 0x876 returns; preserr clears it on Cancel).
 *
 * FLAGS: c068 -s -c; c168 base plus -@memarra -@eqopidx -@idx2dld (crdok.c's
 * set) -Q -W -P -1, -@memchr for cybdsgn and -9 -@fold1 for parts[5];
 * optimize -r -x -a; as68 -j -k -q -r -m -g -c.
 */
#include "portab.h"
#include "authscr.h"
#include "btxres.h"
#include "chksave.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "credits.h"
#include "curpane.h"
#include "design.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgpoll.h"
#include "dokey.h"
#include "dsgscr.h"
#include "edtloop.h"
#include "fileact.h"
#include "fileio.h"
#include "kbwait.h"
#include "mainscr.h"
#include "menu.h"
#include "mnubar.h"
#include "mnuitem.h"
#include "mnuitms.h"
#include "mnusel.h"
#include "omega.h"
#include "parsinit.h"
#include "path.h"
#include "pnltitl.h"
#include "prserr.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "string.h"
#include "tdraw.h"
#include "tload.h"
#include "tmlist.h"
#include "tsave.h"
#include "txtpane.h"
#include "user.h"
#include "wrtsym.h"

/*
 * This file's own bss (c068 -G), in the image's order: 0x36488..0x36492.
 */
BYTE prsok;			/* 0x36488 */
BYTE pcontfl;			/* 0x3648a */
BYTE prswarn;			/* 0x3648c */
BYTE *prsline;			/* 0x3648e */

VOID authmnu()
{
	WORD	sel;

	sel = mnusel();
	switch (sel >> 8) {
	case MB_DESK:
		dokey(sel & 0xff);
		break;
	case MB_CYBERTANK:
		switch (sel & 0xff) {
		case CYB_CHASSIS:
			nxtscr = SCR_CHASSIS;
			break;
		case CYB_AI:
			nxtscr = SCR_EDITOR;
			break;
		case CYB_EXIT:
			if (chksave()) {
				nxtscr = SCR_MAIN;
				prtkind = PK_NONE;
			} else
				nxtscr = NX_REDIALOG;
		}
	}
}

WORD authvfy(n, save)
WORD n;
BYTE save;
{
	WORD	x;
	BYTE	name[80];
	BYTE	first;

	TLoad(DISK_OPS, "mainscr", TG_PANEL);
	TLoad(DISK_OPS, "edit", TG_SCREEN);
	btx_load(DISK_OPS, "errors", BTX_TEXT);
	if (save)
		save = 1;
	fileproc(1, "SYNTAX.DAT", 0, rdsyntx);
	parsinit();
	first = (BYTE) -1;
	do {
		setshow(0);
		Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
		Tdraw(AT(0), AT(0), TG_PANEL, TL_BACKDROP);
		Tdraw(AT(0), AT(0), TG_SCREEN, TL_BACKDROP);
		mnubar(4, MNU_DESK, MNU_CYBERTANK, MNU_CAPEDIT, MNU_CAPSULE);
		mnuitms(MB_CYBERTANK, CYB_NEW, CYB_EXIT, MA_DISABLE);
		mnuitms(MB_CAPEDIT, CED_UNDO, CED_EXPAND, MA_DISABLE);
		mnuitms(MB_CAPSULE, CAP_NEW, CAP_PRINT, MA_DISABLE);
		getname(simname, name);
		pnltitl(AT_FAR(-24), AT_MID(-44), 88, "%s %s",
			save ? "Authorizing" : "Verifying", name);
		scrflip();
		setshow((BYTE) -1);
		dlgnew();
		dlgadd(DI_PROC, dlgnul, DS_EXIT,
		       DI_PROC, tnkinfo,
		       DI_PROC, tmlist, DA_POS, AT(18), AT_FAR(-12),
		       DA_H, ED_LISTLEN, DA_W, 0, DA_VAR, &x,
		       DI_BUTTON, AT_FAR(-13), AT_MID(-64), "ECM",
		       DA_COLOR, INK_LABEL, DS_EXIT, DS_DISABLED,
		       DI_BUTTON, AT_FAR(-13), AT_MID(8), "Design",
		       DA_COLOR, INK_LABEL, DS_EXIT, DS_DISABLED, DA_END);
		dlgdraw(0);
		txtopen(AT(13), AT(8), ED_ROWS, ED_COLS, CLR_WHITE);
		txtprt("\n\n\n\n\n\n\n\n\n\n\n\n\n");
		txtnopg();
		if (first) {
			if (save && !crdchk())
				nxtscr = SCR_CHASSIS;
			else if (!parsprg((WORD) save))
				nxtscr = SCR_EDITOR;
			else {
				nxtscr = NX_STAY;
				if (pcend <= pcbase) {
					txtmsg(BTX_TEXT, ER_NOAI + save);
					nxtscr = SCR_EDITOR;
				} else {
					*pcend++ = 0;
					*pcend++ = 0;
					*pcend++ = 0;
					*pcend++ = 0;
				}
			}
			if (nxtscr) {
				if (pcontfl) {
					txtmsg(BTX_TEXT, ER_CANCEL + save);
					kbwait();
				}
				break;
			}
			txtmsg(BTX_TEXT, ER_DONE + save);
			if (save) {
				strcpy(name, simname);
				addext(name, "TNK", (BYTE) -1);
				if (fileact(DISK_USER, name, FA_CREATE, wrttnk,
				    (BYTE) -1)) {
					addext(name, "SYM", (BYTE) -1);
					fileact(DISK_USER, name, FA_CREATE,
					    wrtsym, (BYTE) -1);
				}
			}
		}
		first = 0;
		DLItem(AU_ECM, DC_DISABLED);
		DLItem(AU_DESIGN, DC_DISABLED);
		mnuitms(MB_CYBERTANK, CYB_CHASSIS, CYB_AI, MA_ENABLE);
		mnuitem(MB_CYBERTANK, CYB_EXIT, MA_ENABLE);
		nxtscr = NX_STAY;
		while (!nxtscr) {
			switch (dlgrun(0L, 0L)) {
			case AU_ECM:
				if (chksave()) {
					nxtscr = SCR_MAIN;
					prtkind = PK_NONE;
				} else
					nxtscr = NX_REDIALOG;
				break;
			case AU_DESIGN:
				nxtscr = SCR_EDITOR;
				break;
			}
			authmnu();
		}
		dlgend();
	} while (nxtscr < 0);
	txtclos();
	btx_release(8);
	Tfree(TG_SCREEN);
	Tfree(TG_PANEL);
	return (nxtscr);
}

WORD authscr(n)
WORD n;
{
	return (authvfy(n, (BYTE) -1));
}

WORD vrfyscr(n)
WORD n;
{
	return (authvfy(n, 0));
}

BYTE crdchk()
{
	WORD	credits;
	WORD	i;

	if (usrrec.ur_clr >= 10)
		credits = 15000;
	else
		credits = usrrec.ur_clr * 1000;
	for (i = 0; i < 5; i++) {
		if (!cybdsgn.cybpart[i]) {
			txtmsg(BTX_TEXT, ER_NOCHASSIS);
			return (0);
		}
		credits -= parts[i].pt_cost[cybdsgn.cybpart[i]];
	}
	for (i = 0; i < 9; i++) {
		if (cybdsgn.cybspcl[i])
			credits -= parts[PART_SPECIAL].pt_cost[i];
	}
	if (credits < 0) {
		txtmsg(BTX_TEXT, ER_BUDGET);
		return (0);
	}
	return ((BYTE) -1);
}
