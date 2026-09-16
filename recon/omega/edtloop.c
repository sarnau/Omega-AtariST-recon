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
 * The dialogs' item numbers, in the order dlgadd() creates them.  The
 * editor's: dlgnul, the tank-info pane, the program list, the edit area and
 * the button panel.  The operand dialog's: dlgnul, the tank-info pane, the
 * operand field, OK, for a branching statement (synkind() 2) the two
 * Branch-To buttons, then the title button and the panel.  dlgrun() returns
 * the item that ended the dialog.
 */
#define ED_INFO		2		/* the tank-info pane, in both */
#define OD_EDIT		3		/* the operand field: Return takes it */
#define OD_OK		4		/* OK */
#define OD_TITLE	5		/* the title button: back one level */
#define OD_BRTITLE	7		/* the same behind the Branch-To buttons */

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
	dlgadd(8, dlgnul, 20, 8, tnkinfo,
	       8, edarea, 40, 9982, 12000, 42, 5, 36, 50,
	       1, 9990, 9955, "OK", 20, 37, 42, 32, 64, 38, 209, 0);
	if (synkind() == 2)
		dlgadd(5, 9979, 8024, 6, 44, 34, brchsel,
		       5, 9985, 8028, 6, 44, 34, brchsel, 0);
	dlgadd(5, 9973, align4(12000 - (strlen(titlbuf) * 4 + 8) / 2),
	       6, strlen(titlbuf) * 4 + 8, 34, butproc, 22, 20,
	       5, 8013, 8006, 57, 138, 20, 0);
	nxtscr = 0;
	while (!nxtscr && !(r = dlgrun(0L, edaidle)))
		menucmd(9);
	winset(1, -1);
	edmark(0);
	edcopy(butnum, 15);
	edsel(0);
	if (r == OD_EDIT) {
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
	if (synkind() == 2 && r == OD_BRTITLE
	    || synkind() != 2 && r == OD_TITLE) {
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
		dlgadd(8, dlgnul, 20, 8, tnkinfo,
		       8, tmlist, 40, 8018, 9988, 42, 43, 36, edtopln(),
		       35, &edscrl, 34, edvscrl,
		       8, edarea, 40, 8013, 8008, 42, 57, 36, 138,
		       5, 9973, 8000, 27, 160, 34, butproc, 22, 0);
		nxtscr = 0;
		while (!nxtscr) {
			if (dlgrun(0L, srcidle)) {
				DLItem(ED_INFO, 32, 0);
				if (edspcl)
					edsrdlg();
				else
					oprdlg();
			}
			DLItem(ED_INFO, 32, 0);
			menucmd(9);
		}
		dlgend();
		winset(0, -1);
	} while (nxtscr < -1);
}
