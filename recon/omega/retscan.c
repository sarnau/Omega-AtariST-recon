/*
 * RETSCAN.C - the identification disk's retina check and password login,
 * at 0x13cc2..0x14092.
 *
 * Two link a6 frames and no tail gap, 976 bytes, and 406 bytes of .data at
 * 0x3270e, between scanner.c's strings and the imprint screen's.
 *
 *   0x13cc2  retscan  450  "Look into retinal scanner to record/verify
 *                          retina pattern" -- 2 records, 1 verifies
 *   0x13e84  chkpass  526  "Employee name: %s", "Enter Personal Password"
 *
 * chkpass reads the ID disk, asks for the password over an 8-character
 * field that echoes X's, and compares it case-insensitively with the one on
 * the disk.  A match goes on to retscan(1); a mismatch shows
 * "<< SECURITY BREACH >>  Invalid Password!", sounds the alarm tone and
 * returns 0.  retscan runs the scanner animation and, when recording,
 * writes the user record back to the disk.
 *
 * THE USER RECORD is the 20 bytes committed wrtuid writes: usrrec.ur_clr 0x357ce
 * (the clearance level, one byte), usrrec.ur_name 0x357cf (nine bytes) and usrrec.ur_pass
 * 0x357d8 (the remaining ten).  The first two addresses are committed
 * crdok.c's and mainscr.c's, which bracket the name at nine bytes.
 *
 * NAMES.  retscan, chkpass and usrrec.ur_pass are COINED; so are the callee names
 * dlgmsg, btnbar, iddisk, imprint, edcopy, pwmask and dlgres, from Ghidra
 * leads, and all are provisional.  scanner and idclear are committed
 * scanner.c's; this file first called them scanseq and scanclr.
 *
 * BYTE-IDENTICAL: 976 bytes of text, 0 masked and 0 strong mismatches, and
 * 406 bytes of data identical to the image.
 *
 * FLAGS: the base plus -W -1 -Q -- together they give each ?: between two
 * strings as lea / move.l a0,d0 rather than a direct pea; resume.c carries
 * the same three.
 */
#include "portab.h"
#include "colours.h"
#include "coords.h"
#include "ctrtext.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "dlgtone.h"
#include "drawbox.h"
#include "dupmode.h"
#include "edinsdel.h"
#include "editor.h"
#include "editscr.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "fillrec.h"
#include "iddisk.h"
#include "imprint.h"
#include "logdlg.h"
#include "omega.h"
#include "prntat.h"
#include "retscan.h"
#include "scanner.h"
#include "string.h"
#include "txtprnt.h"
#include "user.h"

BOOLEAN retscan(mode)
WORD	mode;
{
	WORD	res;

	fillrec(AT(27), AT(8), AT(37), AT(108), CLR_WHITE);
	prntat(AT(27), AT(20), TX_INVERSE, "Identification Disk");
	prntat(AT(32), AT(36), TX_INVERSE, "Authorized");
	dlgmsg("\n\ncLook into retinal scanner\ncto %s retina pattern!\ncPress Enter to scan.",
		mode == RET_RECORD ? "record" : "verify");
	fillrec(AT(38), AT(14), AT(39), AT(100), CLR_RED);
	fillrec(AT(45), AT(14), AT(46), AT(100), CLR_RED);
	ctrtext(AT(40), AT(14), 86, INK_TEXT, "%s Recognized", usrrec.ur_name);
	ctrtext(AT(81), AT(57), 50, INK_TEXT, "Standing By");
	res = dlgrun(0L, 0L);
	if (res == LG_BUTTON2) {
		ctrtext(AT(81), AT(57), 50, INK_TEXT, "    Off    ");
		idclear();
		return 0;
	}
	scanner();
	if (mode == RET_RECORD)
		imprint();
	dlgmsg("cRetina Pattern %s\n%s%s",
		mode == RET_RECORD ? "Recorded" : "Verified",
		"cEntry Access Approved\n\n", "cPress Enter to enter OSI!");
	res = dlgrun(0L, 0L);
	if (res == LG_BUTTON2) {
		idclear();
		return 0;
	}
	return (BYTE) -1;
}

BOOLEAN chkpass()
{
	BYTE	pass[10];

	if (!iddisk(1))
		return 0;
	btnbar(4);
	fillrec(AT(38), AT(8), AT(62), AT(110), CLR_WHITE);
	ctrtext(AT(38), AT(8), 100, INK_TEXT, "Employee name: %s",
	    usrrec.ur_name);
	ctrtext(AT(42), AT(8), 100, INK_TEXT, "Enter Personal Password");
	drawbox(AT(47), AT(37), AT(55), AT(79), CLR_RED);
	ctrtext(AT(57), AT(8), 100, INK_TEXT, "Press Enter to authorize!");
	edfmt(EF_NAME, EDLEN_NAME);
	edsel(EB_FIELD);
	edmark(MK_START);
	delrgn(MK_END);
	DLItem(LG_EDIT, DA_POS, AT(49), AT(40));
	winset(WIN_PANE, EB_FIELD, AT(49), AT(40), 1, 9);
	DLItem(LG_EDIT, DC_HIDDEN);
	dlgres = dlgrun(0L, pwmask);
	if (dlgres == LG_BUTTON2)
		return 0;
	DLItem(LG_EDIT, DS_HIDDEN);
	winset(WIN_PANE, EB_NONE);
	edmark(MK_START);
	edcopy(pass, EDLEN_NAME);
	if (stricmp(pass, usrrec.ur_pass)) {
		return retscan(RET_VERIFY);
	} else {
		dlgmsg("%s%s%s", "\nc<< SECURITY BREACH >>\n\n", "cInvalid Password!\n",
			"cPress Enter to continue.");
		dtone();
		dlgres = dlgrun(0L, 0L);
		return 0;
	}
}
