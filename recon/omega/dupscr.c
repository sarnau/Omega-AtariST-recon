/*
 * DUPSCR.C - the Duplicator screen (screen 15) and the syntax editor's
 * title-line helpers, at 0x0e21c..0x0e704 (1256 bytes).
 *
 *   0x0e21c  dupscr   834  the Duplicator: panels, category buttons, dlgrun loop
 *   0x0e55e  align4    18  round up to a multiple of 4
 *   0x0e570  ttldraw   92  draw titlbuf centred in a captioned panel
 *   0x0e5cc  ttlhit   148  did a click land inside the title box?
 *   0x0e660  ttlmark  164  fill the bar under the title
 *
 * The data is 112 bytes at 0x32256..0x322c5: dupscr's eleven literals in
 * argument order, "dup" through "Tanks", followed by "Branch To", which
 * belongs to the button panel above.
 *
 * PROBABLY TWO FILES.  The four helpers from 0xe55e push no literal, and
 * every one of their callers is at 0xe704 or above; butrows 0x36b02 is used
 * only there too.  By the caller graph they belong with the button panel
 * (butpanl 0xe704), not with the Duplicator.  Nothing on either side is
 * committed yet, so there was no flag conflict to test; they are kept
 * together until the panel lands.
 *
 * The Duplicator's handlers catbtn .. duplist live below 0xe21c and are
 * named here provisionally: whichever module DEFINES them will win.
 *
 * COINED HERE: dupscr, align4, ttldraw, ttlhit, ttlmark; the handlers catbtn,
 * dupmenu, dupsel, dupmode, dupclr, dupgo, dupidle, duplist; the globals
 * dupdest, dupnams, dupmark, butrows.
 *
 * c168: base + -K -@bopnr -@relvh (the same set as mnudraw.o).  All three
 * are inert on dupscr and align4.
 */
#include "portab.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgpoll.h"
#include "dupgo.h"
#include "dupmode.h"
#include "dupscr.h"
#include "fileact.h"
#include "fillrec.h"
#include "keyget.h"
#include "menu.h"
#include "mnubar.h"
#include "pnltitl.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "scrsize.h"
#include "string.h"
#include "tdraw.h"
#include "tload.h"
#include "tnkpane.h"
#include "tsave.h"
#include "unscale.h"

WORD dupscr(n)
WORD n;
{
	TLoad(DISK_OPS, "dup", TG_SCREEN);
	dupdest = -1;
	dupnams = fldmap;
	do {
		setshow(0);
		Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
		Tdraw(AT(0), AT(0), TG_SCREEN, TL_BACKDROP);
		Tdraw(AT(12), AT(12), TG_ALWAYS, AL_FIELD);
		pnltitl(AT(12), AT_MID(12), 56, "Categories");
		pnltitl(AT_FAR(-34), AT(12), 60, "Information");
		mnubar(2, MNU_DESK, MNU_DUP);
		dlgnew();
		dlgadd(DI_PROC, dlgnul, DS_EXIT,
		       DI_PROC, tnkinfo,
		       DI_KEY, duplist, DA_END);
		tnkpane(AT(22), AT(8), AT_FAR(-36), AT_MID(16),
		    AT(36), AT_MID(-4), AT(31), AT(16), 6, DU_PANE);
		dlgadd(DI_BUTTON, AT_FAR(-27), AT_MID(12), "Select", DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CALL, dupsel,
		       DI_BUTTON, AT_FAR(-19), AT_MID(12), "Destination",
		       DS_ALT, DA_COLOR, INK_LABEL, DA_CALL, dupgo,
		       DI_BUTTON, AT_FAR(-11), AT_MID(12), "Clear", DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CALL, dupclr,
		       DI_BUTTON, AT(21), AT_MID(12), "Tank Designs",
		       DA_KEY, 'd', DS_ALT, DA_COLOR, INK_LABEL,
		       DA_CHOSEN, INK_CHOSEN, DS_DISABLED, DA_CALL, catbtn,
		       DA_END);
		dlgadd(DI_BUTTON, AT(29), AT_MID(12), "Battlefields",
		       DA_KEY, 'b', DS_ALT, DA_COLOR, INK_LABEL,
		       DA_CHOSEN, INK_CHOSEN, DA_CALL, catbtn,
		       DI_BUTTON, AT(37), AT_MID(12), "Capsules", DA_KEY, 'c',
		       DS_ALT, DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DA_CALL, catbtn,
		       DI_BUTTON, AT(45), AT_MID(12), "Sim. Designs",
		       DA_KEY, 's', DS_ALT, DA_COLOR, INK_LABEL,
		       DA_CHOSEN, INK_CHOSEN, DA_CALL, catbtn,
		       DI_BUTTON, AT(53), AT_MID(12), "Tanks", DA_KEY, 't',
		       DS_ALT, DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DA_CALL, catbtn, DA_END);
		dupmark = 0;
		dupmode(0);
		dlgdraw(0);
		scrflip();
		nxtscr = NX_STAY;
		while (!nxtscr) {
			dlgrun(0L, dupidle);
			dupmenu();
		}
		dlgend();
	} while (nxtscr < 0);
	Tfree(TG_SCREEN);
	return (nxtscr);
}

WORD align4(x)
WORD x;
{
	return ((x + 3) & ~3);
}

VOID ttldraw()
{
	pnltitl(AT_FAR(-27), align4(AT_MID(0) - TITLEW(strlen(titlbuf)) / 2),
		TITLEW(strlen(titlbuf)), titlbuf);
}

WORD ttlhit(x, y)
WORD x, y;
{
	WORD row, col;

	unscale(AT_FAR(-27), align4(AT_MID(0) - TITLEW(strlen(titlbuf)) / 2),
		x, y, &row, &col);
	if (row >= 0 && row < butrows
	    && col >= 0 && col < TITLEW(strlen(titlbuf)))
		return ((BYTE) -1);
	else
		return (0);
}

VOID ttlmark()
{
	WORD row, col;

	scalexy(AT_FAR(-27), align4(AT_MID(0) - TITLEW(strlen(titlbuf)) / 2),
	    &row, &col);
	row++;
	if (scrhigh() >= 300)
		row++;
	fillrec(row, col, AT_FAR(-22),
	    align4(AT_MID(0) + TITLEW(strlen(titlbuf)) / 2), CLR_INVERT);
}
