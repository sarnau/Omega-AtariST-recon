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
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgpoll.h"
#include "dupgo.h"
#include "dupmode.h"
#include "dupscr.h"
#include "fillrec.h"
#include "keyget.h"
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
	TLoad(1, "dup", 1);
	dupdest = -1;
	dupnams = fldmap;
	do {
		setshow(0);
		Tdraw(8000, 8000, 0, 41);
		Tdraw(8000, 8000, 1, 0);
		Tdraw(8012, 8012, 0, 47);
		pnltitl(8012, 12012, 56, "Categories");
		pnltitl(9966, 8012, 60, "Information");
		mnubar(2, 0, 14);
		dlgnew();
		dlgadd(DI_PROC, dlgnul, DS_EXIT,
		       DI_PROC, tnkinfo,
		       DI_KEY, duplist, DA_END);
		tnkpane(8022, 8008, 9964, 12016, 8036, 11996, 8031, 8016, 6,
		    DU_PANE);
		dlgadd(DI_BUTTON, 9973, 12012, "Select", DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CALL, dupsel,
		       DI_BUTTON, 9981, 12012, "Destination", DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CALL, dupgo,
		       DI_BUTTON, 9989, 12012, "Clear", DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CALL, dupclr,
		       DI_BUTTON, 8021, 12012, "Tank Designs", DA_KEY, 'd',
		       DS_ALT, DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DS_DISABLED, DA_CALL, catbtn, DA_END);
		dlgadd(DI_BUTTON, 8029, 12012, "Battlefields", DA_KEY, 'b',
		       DS_ALT, DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DA_CALL, catbtn,
		       DI_BUTTON, 8037, 12012, "Capsules", DA_KEY, 'c', DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DA_CALL, catbtn,
		       DI_BUTTON, 8045, 12012, "Sim. Designs", DA_KEY, 's',
		       DS_ALT, DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DA_CALL, catbtn,
		       DI_BUTTON, 8053, 12012, "Tanks", DA_KEY, 't', DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DA_CALL, catbtn, DA_END);
		dupmark = 0;
		dupmode(0);
		dlgdraw(0);
		scrflip();
		nxtscr = 0;
		while (!nxtscr) {
			dlgrun(0L, dupidle);
			dupmenu();
		}
		dlgend();
	} while (nxtscr < 0);
	Tfree(1);
	return (nxtscr);
}

WORD align4(x)
WORD x;
{
	return ((x + 3) & ~3);
}

VOID ttldraw()
{
	pnltitl(9973, align4(12000 - (strlen(titlbuf) * 4 + 8) / 2),
		strlen(titlbuf) * 4 + 8, titlbuf);
}

WORD ttlhit(x, y)
WORD x, y;
{
	WORD row, col;

	unscale(9973, align4(12000 - (strlen(titlbuf) * 4 + 8) / 2), x, y,
		&row, &col);
	if (row >= 0 && row < butrows && col >= 0 && col < strlen(titlbuf) * 4 + 8)
		return ((BYTE) -1);
	else
		return (0);
}

VOID ttlmark()
{
	WORD row, col;

	scalexy(9973, align4(12000 - (strlen(titlbuf) * 4 + 8) / 2), &row, &col);
	row++;
	if (scrhigh() >= 300)
		row++;
	fillrec(row, col, 9978, align4(12000 + (strlen(titlbuf) * 4 + 8) / 2), 129);
}
