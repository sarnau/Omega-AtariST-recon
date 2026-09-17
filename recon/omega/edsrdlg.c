/*
 * EDSRDLG.C - the Replace half of the editor's Search/Replace dialog, at
 * 0x0f27a..0x0f6e6 (1132 bytes), and its four literals at 0x3232c.
 *
 *   0x0f27a  edrpset  428  turn the Search dialog into the Replace one
 *   0x0f426  edrpdo   286  Search (4), Do One (6), Do All (7)
 *   0x0f544  edsrdlg  418  the Search/Replace dialog loop
 *
 * edsrdlg's only reference is edtloop's call at 0x0fb3e; edrpset and edrpdo
 * are called only from edsrdlg.  The flags differ from editscr.c's (no -E,
 * c068 -c), so this code was not compiled with editscr.c's command line.
 *
 * NAMES.  COINED: edrpset, edrpdo, edsrdlg, menucmd 0x9ad0 and edrepl
 * 0x36aee (the replacement text).  edfind, srchdo, srchdlg, srchstr and
 * edfound are srchdlg.c's; ttldraw is dupscr.c's.
 *
 * FLAGS: c068 -s -c; c168 the base minus -E, plus -W -Q.
 */
#include "portab.h"
#include "butinit.h"
#include "butnext.h"
#include "butpanl.h"
#include "commons.h"
#include "coords.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "dupmode.h"
#include "dupscr.h"
#include "edarea.h"
#include "edcmds.h"
#include "eddisp.h"
#include "edinsdel.h"
#include "editor.h"
#include "editscr.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "edsrdlg.h"
#include "menucmd.h"
#include "pnltitl.h"
#include "srchdlg.h"
#include "stdio.h"
#include "string.h"
#include "tdraw.h"

VOID edrpset()
{
	BYTE	title[32];

	DLItem(SR_SEARCH, DA_TEXT, "Skip");
	DLItem(SR_DONE, DS_HIDDEN);
	DLItem(SR_DONE, DC_HIDDEN);
	DLItem(SR_DOONE, DC_HIDDEN);
	DLItem(SR_DOALL, DC_HIDDEN);
	DLItem(SR_REPLACE, DS_HIDDEN);
	Tdraw(AT(0), AT(0), TG_SCREEN, EDT_PANEL);
	dlgdraw((BYTE) -1);
	Tdraw(AT_FAR(-18), AT_MID(0), TG_ALWAYS, AL_FIELD);
	pnltitl(AT_FAR(-19), AT(16), 60, "Replace With:");
	winset(WIN_LINE, EB_FIELD, AT_FAR(-18), AT_MID(0), 1, 12);
	edsel(EB_FIELD);
	edmark(MK_START);
	delrgn(MK_END);
	if (!stricmp(edrepl, "")) {
		(BYTE) EdInsStr(edrepl);
		edmark(MK_END);
		edsetmk(MK_ANCHOR);
		edmark(MK_START);
		edcursw((BYTE) -1);
	} else
		edcursw(0);
	EdDisplay(0);
	sprintf(title, "Replace \"%s\"", srchstr);
	strcpy(titlbuf, title);
	ttldraw();
}

VOID edrpdo(item)
WORD *item;
{
	edsel(EB_FIELD);
	edmark(MK_START);
	edcopy(edrepl, EB_FIELDSIZE);
	edsel(EB_TEXT);
	switch (*item) {
	case SR_SEARCH:
		edcursw(0);
		if (!(edfound = edfind(srchstr)))
			edfound = edfind(srchstr);
		break;
	case SR_DOONE:
	case SR_DOALL:
		do {
			edcmd = EC_REPLACE;
			EdSaveUndo();
			EdShowPnt();
			EdDisplay(0);
			delrgn(MK_ANCHOR);
			edcursw(0);
			(BYTE) EdInsStr(edrepl);
		} while ((edfound = edfind(srchstr)) && *item == SR_DOALL);
		if (*item == SR_DOALL || !edfound)
			*item = 20;
		edchg = (BYTE) -1;
		break;
	}
}

VOID edsrdlg()
{
	WORD	item;
	BYTE	again;

	do {
		again = 0;
		srchdlg();
		do {
			nxtscr = NX_STAY;
			while (!nxtscr && !(item = dlgrun(0L, edaidle)))
				menucmd(SCR_EDITOR);
			if (item == SR_TITLE && !edfound)
				item = SR_DONE;
			if (edspcl && item == SR_REPLACE) {
				edfound = (BYTE) -1;
				edrpset();
			}
			if (edfound && (item == SR_DOALL || item == SR_DOONE
			    || item == SR_SEARCH)) {
				edsel(EB_TEXT);
				edrpdo(&item);
				EdShowPnt();
				EdDisplay(0);
				edsel(EB_FIELD);
			}
			if (item == SR_SEARCH && !edfound)
				srchdo();
		} while ((item == SR_SEARCH || item == SR_REPLACE
		    || item == SR_DOONE || item == SR_DOALL) && !nxtscr);
		winset(WIN_LINE, EB_NONE);
		edsel(EB_TEXT);
		if (item == 8 || item == 20)
			again = (BYTE) -1;
		else {
			butclr();
			butnext((BYTE) -1);
			butpanl((BYTE) -1);
			edspcl = 0;
			if (!nxtscr)
				nxtscr = NX_REDIALOG;
			edfmt(EF_TEXT,
	    prtkind == PK_CAPSULE ? EDLEN_CAPSULE : EDLEN_TEXT);
		}
	} while (again == -1);
}
