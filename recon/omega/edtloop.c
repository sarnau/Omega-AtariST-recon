/*
 * EDTLOOP.C - the program editor's dialog loop and its operand-entry dialog,
 * at 0x0f6e6..0x0fb94 (1198 bytes).  Two link a6 frames, no tail gap.
 *
 *   0x0f6e6  oprdlg   816  type an operand into edit buffer 3, then into butnum
 *   0x0fa16  edtloop  382  the editor's dialog loop (named by editscr.c)
 *
 * Data: "OK" at 0x32350..0x32353, the only literal, directly below
 * editscr.c's pool at 0x32354.
 *
 * BOUNDARY with editscr.c at 0x0fb94: no flag conflict -- concatenated under
 * the union they build to 2498 bytes, 0/0, with 40 data bytes matching the
 * image.  Weak evidence; kept as two files.
 *
 * NAMES.  oprdlg is COINED; edtloop is editscr.c's.  The editor dialog's
 * helpers are srchdlg.c's and edsrdlg.c's names; butproc 0xe9da, edreset
 * 0x914e and menucmd 0x9ad0 are still coined.
 *
 * c168: base + -Q -W -K -@bopnr -@relvh (dupscr.c's -K -@bopnr -@relvh plus
 * -Q -W).  -@bopnrv works in place of -@bopnr.
 */
#include "portab.h"
#include "butadd.h"
#include "butinit.h"
#include "butnext.h"
#include "butpanl.h"
#include "buttons.h"
#include "commons.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgpoll.h"
#include "dupmode.h"
#include "dupscr.h"
#include "edarea.h"
#include "edcmds.h"
#include "edinsdel.h"
#include "editscr.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "edsrdlg.h"
#include "edtloop.h"
#include "menucmd.h"
#include "srchdlg.h"
#include "string.h"
#include "synkind.h"
#include "tmlist.h"

/*
 * The dialogs' item numbers, counted from 0 in the order dlgadd() creates
 * them.  The editor's: dlgnul, the tank-info pane, the program list, the
 * edit area and the button panel.  The operand dialog's: dlgnul, the
 * tank-info pane, the operand field, OK, for a branching statement
 * (synkind() 2) the two Branch-To areas, then the title and the panel.
 * dlgrun() returns the item that ended the dialog.
 */
#define ED_LIST		2		/* the editor's program list */
#define OD_OK		3		/* OK: take the operand */
#define OD_PANEL	5		/* the button panel: start again */
#define OD_BRPANEL	7		/* after the Branch-To areas */

VOID oprdlg()
{
	WORD	r;

	dlgend();
	pnlnrow = 0;
	edsel(3);
	if (synkind() == 3)
		edfmt(3, 12);
	else
		edfmt(3, 12);
	edmark(0);
	delrgn(1);
	butnext((BYTE) -1);
	bartitl();
	winset(1, 3, 9982, 12000, 1, 12);
	dlgnew();
	dlgadd(DI_PROC, dlgnul, DS_EXIT,
	       DI_PROC, tnkinfo,
	       DI_PROC, edarea, DA_POS, 9982, 12000, DA_H, 5, DA_W, 50,
	       DI_BUTTON, 9990, 9955, "OK", DS_EXIT, DA_IMG, 42, DA_KEY, 64,
	       DA_COLOR, 209, DA_END);
	if (synkind() == 2)
		dlgadd(DI_AREA, 9979, 8024, 6, 44, DA_CALL, brchsel,
		       DI_AREA, 9985, 8028, 6, 44, DA_CALL, brchsel, DA_END);
	dlgadd(DI_AREA, 9973, align4(12000 - (strlen(titlbuf) * 4 + 8) / 2), 6,
	       strlen(titlbuf) * 4 + 8, DA_CALL, butproc, DS_ALT, DS_EXIT,
	       DI_AREA, 8013, 8006, 57, 138, DS_EXIT, DA_END);
	nxtscr = 0;
	while (!nxtscr && !(r = dlgrun(0L, edaidle)))
		menucmd(9);
	winset(1, -1);
	edmark(0);
	edcopy(butnum, 15);
	edsel(0);
	if (r == OD_OK) {
		if (syntype == BT_TEMPLATE) {
			butthen = (BYTE) -1;
			syntype = BT_CMD;
			butnext(0);
		} else {
			butadd(BN_CONST);
			butnext((BYTE) -1);
		}
		butpanl((BYTE) -1);
	}
	if (synkind() == 2 && r == OD_BRPANEL
	    || synkind() != 2 && r == OD_PANEL) {
		butclr();
		butnext((BYTE) -1);
		butpanl((BYTE) -1);
	}
	if (!nxtscr)
		nxtscr = -2;
	edfmt(0, prtkind == 2 ? 4096 : 5120);
}

VOID edtloop()
{
	edreset();
	do {
		winset(0, 0, 8013, 8008, 14, 34);
		if (edshpnt) {
			EdShowPnt();
			edshpnt = 0;
		}
		edscrl = 0;
		dlgnew();
		dlgadd(DI_PROC, dlgnul, DS_EXIT,
		       DI_PROC, tnkinfo,
		       DI_PROC, tmlist, DA_POS, 8018, 9988, DA_H, 43,
		       DA_W, edtopln(), DA_VAR, &edscrl, DA_CALL, edvscrl,
		       DI_PROC, edarea, DA_POS, 8013, 8008, DA_H, 57,
		       DA_W, 138,
		       DI_AREA, 9973, 8000, 27, 160, DA_CALL, butproc, DS_ALT,
		       DA_END);
		nxtscr = 0;
		while (!nxtscr) {
			if (dlgrun(0L, srcidle)) {
				DLItem(ED_LIST, DA_VALUE, 0);
				if (edspcl)
					edsrdlg();
				else
					oprdlg();
			}
			DLItem(ED_LIST, DA_VALUE, 0);
			menucmd(9);
		}
		dlgend();
		winset(0, -1);
	} while (nxtscr < -1);
}
