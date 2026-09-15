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

EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID pnltitl();			/* 0x2389e -- framed panel with a caption */
EXTERN VOID mnubar();			/* 0x237a8 -- build the menu bar (varargs) */
EXTERN VOID dlgnew();			/* 0xd1c2 -- start a fresh item list */
EXTERN VOID dlgadd();			/* 0xd1ea -- "To many dialog items" */
EXTERN VOID dlgdraw();			/* 0xd4b4 -- draw every item once */
EXTERN VOID dlgrun();			/* 0xd530 -- one pass of the dialog loop */
EXTERN VOID dlgend();			/* 0xd86a -- message 6 to every item */
EXTERN VOID tnkpane();			/* 0x14cc4 -- the scrolling list pane */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID catbtn();			/* 0xda4e */
EXTERN VOID dupmenu();			/* 0xdaa6 */
EXTERN VOID dupsel();			/* 0xdaec */
EXTERN VOID dupmode();			/* 0xdbd0 */
EXTERN VOID dupclr();			/* 0xdd22 */
EXTERN VOID dupgo();			/* 0xdde4 */
EXTERN VOID dupidle();			/* 0xe142 */
EXTERN VOID duplist();			/* 0xe1b2 */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN VOID unscale();			/* 0x2c002 */
EXTERN VOID scalexy();			/* 0x2be24 */
EXTERN WORD scrhigh();			/* 0x2a01c */
EXTERN VOID fillrec();			/* 0x29626 */

EXTERN WORD dupdest;			/* 0x36a8c */
EXTERN LONG dupnams;			/* 0x36ade -- 9-byte names; dupgo.c indexes it as a LONG */
EXTERN BYTE dupmark;			/* 0x36ae6 */
EXTERN WORD butrows;			/* 0x36b02 */
EXTERN WORD nxtscr;			/* 0x390bc -- why the loop ended */
EXTERN BYTE titlbuf[];			/* 0x39282 -- the title the editor draws */
EXTERN BYTE fldmap[];			/* 0x39f0e */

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
		dlgadd(8, dlgnul, 20, 8, tnkinfo, 7, duplist, 0);
		tnkpane(8022, 8008, 9964, 12016, 8036, 11996, 8031, 8016, 6, 3);
		dlgadd(1, 9973, 12012, "Select", 22, 38, 209, 34, dupsel,
		       1, 9981, 12012, "Destination", 22, 38, 209, 34, dupgo,
		       1, 9989, 12012, "Clear", 22, 38, 209, 34, dupclr,
		       1, 8021, 12012, "Tank Designs", 32, 100, 22, 38, 209, 42, 210, 16, 34, catbtn,
		       0);
		dlgadd(1, 8029, 12012, "Battlefields", 32, 98, 22, 38, 209, 42, 210, 34, catbtn,
		       1, 8037, 12012, "Capsules", 32, 99, 22, 38, 209, 42, 210, 34, catbtn,
		       1, 8045, 12012, "Sim. Designs", 32, 115, 22, 38, 209, 42, 210, 34, catbtn,
		       1, 8053, 12012, "Tanks", 32, 116, 22, 38, 209, 42, 210, 34, catbtn,
		       0);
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
