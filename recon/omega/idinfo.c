/*
 * IDINFO.C - the identification disk's "Enter Personal Info" screen, 0x14092.
 *
 * One function, 772 bytes, one link a6,#-2 frame; the rts at 0x14394 is
 * followed directly by the login screen's link at 0x14396, its only caller
 * (jsr at 0x14444, dialog results 2 and 3).  .data is the 70 bytes at
 * 0x328a4..0x328e9, directly after "...Press Enter to continue." and before
 * the login screen's "start" at 0x328ea.
 *
 * Unless in hard-drive mode, it first asks for an ID disk (iddisk(2), the
 * "personnel imprinting" variant) and gives up on Cancel.  Then it draws the
 * panel, opens two eight-character edit windows -- name at 8012, password at
 * 8064 -- and runs the dialog; button 1 while the name window is active
 * moves to the password window, anything else leaves the loop.  Cancel (2)
 * returns 0.  Otherwise it copies both fields into the 20-byte user record
 * wrtuid() writes (usrrec.ur_clr, usrrec.ur_name[9], usrrec.ur_pass[10]), resets the clearance to
 * 1 and returns what the retinal scan in "record" mode returns.
 *
 * NAMES.  This file's agent called the function imprint, but committed
 * retscan.c already gives that name to 0x13592, the routine that shows
 * "Imprinting in Progress!" and writes the record -- so this, the screen
 * that collects the name and password, is idinfo.  0x10852 follows
 * retscan.c's edcopy; this agent had called it edget.  All other callee
 * names are COINED from Ghidra leads and provisional.
 *
 * BYTE-IDENTICAL: 772 bytes of text, 0 masked and 0 strong mismatches, and
 * 70 bytes of data identical to the image.
 *
 * FLAGS: the base plus c068 -c (the two BYTE locals packed into a two-byte
 * frame) and c168 -W -1.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "ctrtext.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "drawbox.h"
#include "dupmode.h"
#include "edbswap.h"
#include "edinsdel.h"
#include "editscr.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "fillrec.h"
#include "iddisk.h"
#include "idinfo.h"
#include "imprint.h"
#include "logdlg.h"
#include "omega.h"
#include "prntat.h"
#include "retscan.h"
#include "user.h"

BYTE idinfo()
{
	BYTE	ok;
	BYTE	done;

	if (!hdmode && !iddisk(2))
		return (0);
	btnbar(4);
	fillrec(AT(38), AT(8), AT(62), AT(110), 1);
	ctrtext(AT(39), AT(8), 100, 16, "Enter Personal Info");
	drawbox(AT(44), AT(8), AT(52), AT(57), 2);
	drawbox(AT(44), AT(59), AT(52), AT(108), 2);
	prntat(AT(53), AT(8), 16, "  (name)      (password)");
	ctrtext(AT(57), AT(8), 100, 16, "Press Enter to imprint.");
	edfmt((BYTE) -1, 8);
	edsel(3);
	winset(1, 3, AT(46), AT(64), 1, 9);
	edmark(0);
	delrgn(1);
	edblink(0);
	edsel(2);
	winset(0, 2, AT(46), AT(12), 1, 9);
	edmark(0);
	delrgn(1);
	DLItem(LG_EDIT, DA_POS, AT(46), AT(12));
	DLItem(LG_EDIT, DC_HIDDEN);
	DLItem(LG_PASS, DA_POS, AT(46), AT(64));
	DLItem(LG_PASS, DC_HIDDEN);
	edpane = 2;
	DLItem(LG_BUTTON1, DS_DISABLED);
	done = 0;
	while (!done) {
		dlgres = dlgrun(0L, edidle);
		if (dlgres == LG_BUTTON1 && edpane == 2)
			paneswp();
		else
			done = -1;
	}
	if (dlgres == LG_BUTTON2)
		return (0);
	DLItem(LG_BUTTON1, DC_DISABLED);
	DLItem(LG_EDIT, DS_HIDDEN);
	DLItem(LG_PASS, DS_HIDDEN);
	winset(0, -1);
	winset(1, -1);
	edsel(2);
	edmark(0);
	edcopy(usrrec.ur_name, 8);
	edsel(3);
	edmark(0);
	edcopy(usrrec.ur_pass, 8);
	usrrec.ur_clr = 1;
	ok = retscan(2);
	return (ok);
}
