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
#include "coords.h"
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
#include "editor.h"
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

VOID oprdlg()
{
	WORD	r;

	dlgend();
	pnlnrow = 0;
	edsel(EB_FIELD);
	if (synkind() == 3)
		edfmt(EF_FIELD, EDLEN_FIELD);
	else
		edfmt(EF_FIELD, EDLEN_FIELD);
	edmark(MK_START);
	delrgn(MK_END);
	butnext((BYTE) -1);
	bartitl();
	winset(WIN_LINE, EB_FIELD, AT_FAR(-18), AT_MID(0), 1, 12);
	dlgnew();
	dlgadd(DI_PROC, dlgnul, DS_EXIT,
	       DI_PROC, tnkinfo,
	       DI_PROC, edarea, DA_POS, AT_FAR(-18), AT_MID(0),
	       DA_H, OD_FIELDH, DA_W, OD_FIELDW,
	       DI_BUTTON, AT_FAR(-10), AT_FAR(-45), "OK", DS_EXIT,
	       DA_IMG, IMG_SHORT, DA_KEY, DK_RETURN, DA_COLOR, INK_LABEL,
	       DA_END);
	if (synkind() == 2)
		dlgadd(DI_AREA, AT_FAR(-21), AT(24), OD_BRANCHH, OD_BRANCHW,
		       DA_CALL, brchsel,
		       DI_AREA, AT_FAR(-15), AT(28), OD_BRANCHH, OD_BRANCHW,
		       DA_CALL, brchsel, DA_END);
	dlgadd(DI_AREA, AT_FAR(-27),
	       align4(AT_MID(0) - (strlen(titlbuf) * 4 + 8) / 2), OD_TITLEH,
	       strlen(titlbuf) * 4 + 8, DA_CALL, butproc, DS_ALT, DS_EXIT,
	       DI_AREA, AT(13), AT(6), ED_TEXTH, ED_TEXTW, DS_EXIT, DA_END);
	nxtscr = NX_STAY;
	while (!nxtscr && !(r = dlgrun(0L, edaidle)))
		menucmd(SCR_EDITOR);
	winset(WIN_LINE, EB_NONE);
	edmark(MK_START);
	edcopy(butnum, EB_FIELDSIZE);
	edsel(EB_TEXT);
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
		nxtscr = NX_REDIALOG;
	edfmt(EF_TEXT,
	    prtkind == PK_CAPSULE ? EDLEN_CAPSULE : EDLEN_TEXT);
}

VOID edtloop()
{
	edreset();
	do {
		winset(WIN_PANE, EB_TEXT, AT(13), AT(8), ED_ROWS, ED_COLS);
		if (edshpnt) {
			EdShowPnt();
			edshpnt = 0;
		}
		edscrl = 0;
		dlgnew();
		dlgadd(DI_PROC, dlgnul, DS_EXIT,
		       DI_PROC, tnkinfo,
		       DI_PROC, tmlist, DA_POS, AT(18), AT_FAR(-12),
		       DA_H, ED_LISTLEN, DA_W, edtopln(), DA_VAR, &edscrl,
		       DA_CALL, edvscrl,
		       DI_PROC, edarea, DA_POS, AT(13), AT(8), DA_H, ED_TEXTH,
		       DA_W, ED_TEXTW,
		       DI_AREA, AT_FAR(-27), AT(0), ED_PANELH, ED_PANELW,
		       DA_CALL, butproc, DS_ALT, DA_END);
		nxtscr = NX_STAY;
		while (!nxtscr) {
			if (dlgrun(0L, srcidle)) {
				DLItem(ED_LIST, DA_VALUE, 0);
				if (edspcl)
					edsrdlg();
				else
					oprdlg();
			}
			DLItem(ED_LIST, DA_VALUE, 0);
			menucmd(SCR_EDITOR);
		}
		dlgend();
		winset(WIN_PANE, EB_NONE);
	} while (nxtscr < NX_REPAINT);
}
