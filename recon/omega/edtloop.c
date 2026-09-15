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

EXTERN VOID edreset();			/* 0x914e */
EXTERN VOID menucmd();			/* 0x9ad0 */
EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN VOID dlgend();			/* 0xd86a */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN WORD align4();			/* 0xe55e */
EXTERN VOID butpanl();			/* 0xe704 */
EXTERN WORD butproc();			/* 0xe9da */
EXTERN VOID bartitl();			/* 0xec30 */
EXTERN WORD brchsel();			/* 0xecfe */
EXTERN WORD edvscrl();			/* 0xed56 */
EXTERN WORD srcidle();			/* 0xedda */
EXTERN VOID edsrdlg();			/* 0xf544 */
EXTERN VOID winset();			/* 0xfef6 */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN VOID edcopy();			/* 0x10852 */
EXTERN WORD edtopln();			/* 0x10a62 */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN VOID EdShowPnt();		/* 0x11784 */
EXTERN VOID edfmt();			/* 0x11aba */
EXTERN WORD edarea();			/* 0x11ad2 */
EXTERN WORD edaidle();			/* 0x1206a */
EXTERN VOID butclr();			/* 0x1caa2 */
EXTERN VOID butadd();			/* 0x1ce1a */
EXTERN WORD synkind();			/* 0x1d6e4 */
EXTERN VOID butnext();			/* 0x1d7f2 */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID tmlist();			/* 0x27e00 */
EXTERN WORD strlen();			/* 0x2fd64 */

EXTERN BYTE butnum[];			/* 0x32ffa */
EXTERN WORD edscrl;			/* 0x36aea */
EXTERN BYTE edspcl;			/* 0x36aec */
EXTERN BYTE edshpnt;			/* 0x36afe */
EXTERN WORD pnlnrow;			/* 0x36b20 */
EXTERN BYTE butthen;			/* 0x38f88 */
EXTERN WORD prtkind;			/* 0x38f8e */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN WORD syntype;			/* 0x3927e */
EXTERN BYTE titlbuf[];			/* 0x39282 */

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
	if (r == 3) {
		if (syntype == 70) {
			butthen = (BYTE) -1;
			syntype = 252;
			butnext(0);
		} else {
			butadd(1);
			butnext((BYTE) -1);
		}
		butpanl((BYTE) -1);
	}
	if (synkind() == 2 && r == 7 || synkind() != 2 && r == 5) {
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
				DLItem(2, 32, 0);
				if (edspcl)
					edsrdlg();
				else
					oprdlg();
			}
			DLItem(2, 32, 0);
			menucmd(9);
		}
		dlgend();
		winset(0, -1);
	} while (nxtscr < -1);
}
