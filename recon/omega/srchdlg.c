/*
 * SRCHDLG.C - the program editor's button-panel title, scroll bar and the
 * Search half of Search/Replace, at 0x0ec30..0x0f27a (1610 bytes).  Nine
 * link a6 frames, no tail gap, and 102 bytes of .data at 0x322c6 --
 * "Branch To" through "Do All", in text order.
 *
 *   0x0ec30  bartitl  206  the panel title; "Branch To" / "Do" for a branch
 *   0x0ecfe  brchsel   88  the Branch To / Do toggle
 *   0x0ed56  edvscrl  132  the editor's scroll-bar procedure
 *   0x0edda  srcidle   72  the editor's idle procedure: redraw, update item 2
 *   0x0ee22  srchttl  114  title "Search/Replace", panel "Search For:"
 *   0x0ee94  ttlclik   22  the title item: message -3 highlights it
 *   0x0eeaa  edfind   124  edsrch() and select the match; beep on a miss
 *   0x0ef26  srchdo   206  the Search button: "Next" on a hit, else "Search"
 *   0x0eff4  srchdlg  646  build the Search/Replace dialog
 *
 * Every reference to these nine functions comes from 0x0f27a..0x0fb94, the
 * dialog loops above -- evidence that they share a file with edsrdlg.c and
 * edtloop.c; no flag conflict was tested.
 *
 * stricmp() returns TRUE when the strings are EQUAL, so `!stricmp(srchstr,
 * "")' inserts the previous search string only when it is not empty.
 *
 * NAMES.  COINED here, and reconciled across srchdlg.c, edsrdlg.c and
 * edtloop.c when they landed together: the nine functions above, edscrl
 * 0x36aea (the scroll line), srchstr 0x36b08 (the search text), edfound
 * 0x36b1e (the last search found something); pnlnrow 0x36b20 is the button
 * panel's row count, named from butpanl, which sets it from syntype.  align4,
 * ttldraw and ttlmark are dupscr.c's.
 *
 * FLAGS: c068 -s -c; c168 base plus -W -1 -M -K -@relvh -@bopnr.
 */
#include "portab.h"
#include "butgetwd.h"
#include "commons.h"
#include "coords.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgpoll.h"
#include "dlgtone.h"
#include "dupmode.h"
#include "dupscr.h"
#include "edarea.h"
#include "eddisp.h"
#include "edinsdel.h"
#include "editor.h"
#include "editscr.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "edtloop.h"
#include "pnltitl.h"
#include "selmark.h"
#include "slider.h"
#include "srchdlg.h"
#include "string.h"
#include "synkind.h"
#include "tdraw.h"

VOID bartitl()
{
	pnlnrow = 0;
	ttldraw();
	Tdraw(AT_FAR(-18), AT_MID(0), TG_ALWAYS, AL_FIELD);
	if (synkind() == 2) {
		pnltitl(AT_FAR(-21), AT(24), 44, "Branch To");
		selmark(AT_FAR(-21), AT(24), 44);
		pnltitl(AT_FAR(-15), AT(24), 44, "Do");
		butbrch = TRUE;
	} else
		pnltitl(AT_FAR(-19), align4(AT(20)),
		    TITLEW(strlen(ButGetWd(0))), ButGetWd(0));
}

VOID brchsel(n)
WORD n;
{
	BYTE	mode;

	if (n == OD_BRANCH)
		mode = TRUE;
	else
		mode = FALSE;
	if (butbrch != mode) {
		butbrch = mode;
		selmark(AT_FAR(-21), AT(24), 44);
		selmark(AT_FAR(-15), AT(24), 44);
	}
}

VOID edvscrl(item, n)
WORD item;
WORD n;
{
	if (n == SL_PAGEFWD)
		n = ED_ROWS - 1;
	else if (n == SL_PAGEBACK)
		n = -(ED_ROWS - 1);
	if (edscrl + n > edlines())
		n = edlines() - edscrl;
	else if (edscrl + n < 0)
		n = -edscrl;
	edscrl += n;
	EdScroll(n, edscrl);
}

WORD srcidle()
{
	EdDisplay(0);
	DLItem(ED_LIST, DA_W, edlines() + 1);
	DLItem(ED_LIST, DA_VALUE, edtopln());
	return (-1);
}

VOID srchttl()
{
	pnlnrow = 0;
	strcpy(titlbuf, "Search/Replace");
	Tdraw(AT(0), AT(0), TG_SCREEN, EDT_PANEL);
	ttldraw();
	Tdraw(AT_FAR(-18), AT_MID(0), TG_ALWAYS, AL_FIELD);
	pnltitl(AT_FAR(-19), AT(20), 52, "Search For:");
}

VOID ttlclik(n)
WORD n;
{
	if (n == AM_MARK)
		ttlmark();
}

BYTE edfind(s)
BYTE *s;
{
	if (!edsrch(s)) {
		beep();
		edmark(MK_START);
		edsetmk(MK_ANCHOR);
		edcursw(0);
		return (0);
	} else {
		edsetmk(MK_ANCHOR);
		edmove(strlen(s));
		edcursw((BYTE) -1);
		return ((BYTE) -1);
	}
}

VOID srchdo()
{
	edmark(MK_START);
	edcopy(srchstr, 15);
	edsel(EB_TEXT);
	edcursw(0);
	if (edspcl = edfind(srchstr)) {
		DLItem(SR_SEARCH, DA_TEXT, "Next");
		DLItem(SR_REPLACE, DC_DISABLED);
		dlgdraw(0);
	} else {
		DLItem(SR_SEARCH, DA_TEXT, "Search");
		DLItem(SR_REPLACE, DS_DISABLED);
		dlgdraw(0);
	}
	EdShowPnt();
	edsel(EB_FIELD);
	edmark(MK_END);
}

VOID srchdlg()
{
	pnlnrow = 0;
	edspcl = 0;
	edfound = 0;
	dlgend();
	srchttl();
	edsel(EB_FIELD);
	edfmt(EF_FIELD, EDLEN_FIELD);
	edmark(MK_START);
	delrgn(MK_END);
	winset(WIN_LINE, EB_FIELD, AT_FAR(-18), AT_MID(0), 1, 12);
	if (!stricmp(srchstr, "")) {
		(BYTE) EdInsStr(srchstr);
		edmark(MK_END);
		edsetmk(MK_ANCHOR);
		edmark(MK_START);
		edcursw((BYTE) -1);
	} else
		edcursw(0);
	dlgnew();
	dlgadd(DI_PROC, dlgnul, DS_EXIT,
	       DI_PROC, tnkinfo,
	       DI_PROC, edarea, DA_POS, AT_FAR(-18), AT_MID(0),
	       DA_H, SR_FIELDH, DA_W, SR_FIELDW,
	       DI_BUTTON, AT_FAR(-10), AT(116), "Done", DS_EXIT,
	       DA_IMG, IMG_SHORT, DA_COLOR, INK_LABEL,
	       DI_BUTTON, AT_FAR(-10), AT(84), "Search", DS_EXIT,
	       DA_IMG, IMG_SHORT, DA_COLOR, INK_LABEL, DA_KEY, DK_RETURN,
	       DA_END);
	dlgadd(DI_BUTTON, AT_FAR(-10), AT(20), "Replace With", DS_EXIT,
	       DA_COLOR, INK_LABEL, DS_DISABLED,
	       DI_BUTTON, AT_FAR(-10), AT(52), "Do One", DS_EXIT,
	       DA_IMG, IMG_SHORT, DA_COLOR, INK_LABEL, DS_HIDDEN,
	       DI_BUTTON, AT_FAR(-10), AT(20), "Do All", DS_EXIT,
	       DA_IMG, IMG_SHORT, DA_COLOR, INK_LABEL, DS_HIDDEN, DA_END);
	dlgadd(DI_AREA, AT_FAR(-27),
	       align4(AT_MID(0) - TITLEW(strlen(titlbuf)) / 2), SR_TITLEH,
	       TITLEW(strlen(titlbuf)), DA_CALL, ttlclik, DS_ALT, DS_EXIT,
	       DI_AREA, AT(13), AT(6), ED_TEXTH, ED_TEXTW, DS_EXIT, DA_END);
}
