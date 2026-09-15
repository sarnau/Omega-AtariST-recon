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

EXTERN VOID EdSaveUndo();		/* 0x918e */
EXTERN VOID menucmd();			/* 0x9ad0 */
EXTERN VOID dlgdraw();			/* 0xd4b4 */
EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID ttldraw();			/* 0xe570 */
EXTERN VOID butpanl();			/* 0xe704 */
EXTERN BYTE edfind();			/* 0xeeaa */
EXTERN VOID srchdo();			/* 0xef26 */
EXTERN VOID srchdlg();			/* 0xeff4 */
EXTERN VOID winset();			/* 0xfef6 */
EXTERN WORD EdInsStr();			/* 0x1025e */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN VOID edcopy();			/* 0x10852 */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN VOID edsetmk();			/* 0x10f62 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN VOID EdDisplay();		/* 0x110d2 */
EXTERN VOID edcursw();			/* 0x11706 */
EXTERN VOID EdShowPnt();		/* 0x11784 */
EXTERN VOID edfmt();			/* 0x11aba */
EXTERN WORD edaidle();			/* 0x1206a */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID butclr();			/* 0x1caa2 */
EXTERN VOID butnext();			/* 0x1d7f2 */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN BOOLEAN stricmp();		/* 0x2f526 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID sprintf();			/* 0x300e4 */

EXTERN BYTE edspcl;			/* 0x36aec */
EXTERN BYTE edrepl[];			/* 0x36aee */
EXTERN BYTE srchstr[];			/* 0x36b08 */
EXTERN BYTE edfound;			/* 0x36b1e */
EXTERN BYTE edcmd;			/* 0x38f8c */
EXTERN WORD prtkind;			/* 0x38f8e */
EXTERN BYTE edchg;			/* 0x390ba */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE titlbuf[];			/* 0x39282 */

VOID edrpset()
{
	BYTE	title[32];

	DLItem(4, 39, "Skip");
	DLItem(3, 17);
	DLItem(3, 25);
	DLItem(6, 25);
	DLItem(7, 25);
	DLItem(5, 17);
	Tdraw(8000, 8000, 1, 4);
	dlgdraw((BYTE) -1);
	Tdraw(9982, 12000, 0, 47);
	pnltitl(9981, 8016, 60, "Replace With:");
	winset(1, 3, 9982, 12000, 1, 12);
	edsel(3);
	edmark(0);
	delrgn(1);
	if (!stricmp(edrepl, "")) {
		(BYTE) EdInsStr(edrepl);
		edmark(1);
		edsetmk(4);
		edmark(0);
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
	edsel(3);
	edmark(0);
	edcopy(edrepl, 15);
	edsel(0);
	switch (*item) {
	case 4:
		edcursw(0);
		if (!(edfound = edfind(srchstr)))
			edfound = edfind(srchstr);
		break;
	case 6:
	case 7:
		do {
			edcmd = 10;
			EdSaveUndo();
			EdShowPnt();
			EdDisplay(0);
			delrgn(4);
			edcursw(0);
			(BYTE) EdInsStr(edrepl);
		} while ((edfound = edfind(srchstr)) && *item == 7);
		if (*item == 7 || !edfound)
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
			nxtscr = 0;
			while (!nxtscr && !(item = dlgrun(0L, edaidle)))
				menucmd(9);
			if (item == 8 && !edfound)
				item = 3;
			if (edspcl && item == 5) {
				edfound = (BYTE) -1;
				edrpset();
			}
			if (edfound && (item == 7 || item == 6 || item == 4)) {
				edsel(0);
				edrpdo(&item);
				EdShowPnt();
				EdDisplay(0);
				edsel(3);
			}
			if (item == 4 && !edfound)
				srchdo();
		} while ((item == 4 || item == 5 || item == 6 || item == 7) && !nxtscr);
		winset(1, -1);
		edsel(0);
		if (item == 8 || item == 20)
			again = (BYTE) -1;
		else {
			butclr();
			butnext((BYTE) -1);
			butpanl((BYTE) -1);
			edspcl = 0;
			if (!nxtscr)
				nxtscr = -2;
			edfmt(0, prtkind == 2 ? 4096 : 5120);
		}
	} while (again == -1);
}
