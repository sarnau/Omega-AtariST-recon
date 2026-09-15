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

EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN VOID dlgdraw();			/* 0xd4b4 */
EXTERN VOID dlgend();			/* 0xd86a */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN WORD align4();			/* 0xe55e */
EXTERN VOID ttldraw();			/* 0xe570 */
EXTERN VOID ttlmark();			/* 0xe660 */
EXTERN VOID winset();			/* 0xfef6 */
EXTERN WORD EdInsStr();			/* 0x1025e */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN WORD edlines();			/* 0x10816 */
EXTERN VOID edcopy();			/* 0x10852 */
EXTERN WORD edtopln();			/* 0x10a62 */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN BOOLEAN edmove();		/* 0x10c5e */
EXTERN BOOLEAN edsrch();		/* 0x10e5c */
EXTERN VOID edsetmk();			/* 0x10f62 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN VOID EdDisplay();		/* 0x110d2 */
EXTERN VOID edfmt();			/* 0x11aba */
EXTERN VOID EdScroll();			/* 0x1131a */
EXTERN VOID edcursw();			/* 0x11706 */
EXTERN VOID EdShowPnt();		/* 0x11784 */
EXTERN WORD edarea();			/* 0x11ad2 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN BYTE *ButGetWd();		/* 0x1d1c0 */
EXTERN WORD synkind();			/* 0x1d6e4 */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN VOID selmark();			/* 0x239c6 */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN BOOLEAN stricmp();		/* 0x2f526 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN WORD strlen();			/* 0x2fd64 */

EXTERN WORD edscrl;			/* 0x36aea */
EXTERN BYTE edspcl;			/* 0x36aec */
EXTERN BYTE srchstr[];			/* 0x36b08 */
EXTERN BYTE edfound;			/* 0x36b1e */
EXTERN WORD pnlnrow;			/* 0x36b20 */
EXTERN BYTE butbrch;			/* 0x390b8 */
EXTERN BYTE titlbuf[];			/* 0x39282 */

VOID bartitl()
{
	pnlnrow = 0;
	ttldraw();
	Tdraw(9982, 12000, 0, 47);
	if (synkind() == 2) {
		pnltitl(9979, 8024, 44, "Branch To");
		selmark(9979, 8024, 44);
		pnltitl(9985, 8024, 44, "Do");
		butbrch = TRUE;
	} else
		pnltitl(9981, align4(8020), strlen(ButGetWd(0)) * 4 + 8, ButGetWd(0));
}

VOID brchsel(n)
WORD n;
{
	BYTE	mode;

	if (n == 4)
		mode = TRUE;
	else
		mode = FALSE;
	if (butbrch != mode) {
		butbrch = mode;
		selmark(9979, 8024, 44);
		selmark(9985, 8024, 44);
	}
}

VOID edvscrl(item, n)
WORD item;
WORD n;
{
	if (n == 2)
		n = 13;
	else if (n == -2)
		n = -13;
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
	DLItem(2, 36, edlines() + 1);
	DLItem(2, 32, edtopln());
	return (-1);
}

VOID srchttl()
{
	pnlnrow = 0;
	strcpy(titlbuf, "Search/Replace");
	Tdraw(8000, 8000, 1, 4);
	ttldraw();
	Tdraw(9982, 12000, 0, 47);
	pnltitl(9981, 8020, 52, "Search For:");
}

VOID ttlclik(n)
WORD n;
{
	if (n == -3)
		ttlmark();
}

BYTE edfind(s)
BYTE *s;
{
	if (!edsrch(s)) {
		beep();
		edmark(0);
		edsetmk(4);
		edcursw(0);
		return (0);
	} else {
		edsetmk(4);
		edmove(strlen(s));
		edcursw((BYTE) -1);
		return ((BYTE) -1);
	}
}

VOID srchdo()
{
	edmark(0);
	edcopy(srchstr, 15);
	edsel(0);
	edcursw(0);
	if (edspcl = edfind(srchstr)) {
		DLItem(4, 39, "Next");
		DLItem(5, 24);
		dlgdraw(0);
	} else {
		DLItem(4, 39, "Search");
		DLItem(5, 16);
		dlgdraw(0);
	}
	EdShowPnt();
	edsel(3);
	edmark(1);
}

VOID srchdlg()
{
	pnlnrow = 0;
	edspcl = 0;
	edfound = 0;
	dlgend();
	srchttl();
	edsel(3);
	edfmt(3, 12);
	edmark(0);
	delrgn(1);
	winset(1, 3, 9982, 12000, 1, 12);
	if (!stricmp(srchstr, "")) {
		(BYTE) EdInsStr(srchstr);
		edmark(1);
		edsetmk(4);
		edmark(0);
		edcursw((BYTE) -1);
	} else
		edcursw(0);
	dlgnew();
	dlgadd(8, dlgnul, 20, 8, tnkinfo, 8, edarea, 40, 9982, 12000, 42, 5,
	       36, 50, 1, 9990, 8116, "Done", 20, 37, 42, 38, 209, 1, 9990,
	       8084, "Search", 20, 37, 42, 38, 209, 32, 64, 0);
	dlgadd(1, 9990, 8020, "Replace With", 20, 38, 209, 16,
	       1, 9990, 8052, "Do One", 20, 37, 42, 38, 209, 17,
	       1, 9990, 8020, "Do All", 20, 37, 42, 38, 209, 17, 0);
	dlgadd(5, 9973, align4(12000 - (strlen(titlbuf) * 4 + 8) / 2), 6,
	       strlen(titlbuf) * 4 + 8, 34, ttlclik, 22, 20, 5, 8013,
	       8006, 57, 138, 20, 0);
}
