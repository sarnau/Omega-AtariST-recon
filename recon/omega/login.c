/*
 * LOGIN.C - the login screen, at 0x14396..0x144a2.
 *
 * One link a6 frame, 268 bytes, and 138 bytes of .data at 0x328ea -- "start"
 * and the five lines of the employee message -- directly after committed
 * idinfo.c's data.
 *
 * Screen 1 of the screen dispatcher, which calls it at 0x2c654.  It loads the
 * "start" tiles and loops on "Employees: Insert an ID disk into any access
 * slot and press Verify.  Recruits: Either press New or Orient.": Verify runs
 * chkpass, New and Orient both run idinfo, and the sixth button quits.  It
 * repeats until one of those succeeds, then returns screen 20 (quit the
 * game) or 2 (the main screen).
 *
 * WHERE THE FILE ENDS.  The agent built 0x14396..0x1460c as one module and
 * it verifies that way, but the data says two files.  This file's literals
 * end at 0x32974, and the pane's initialised tables -- drive menus, drive
 * names, directory items -- begin exactly there; everything from 0x144a2 on
 * is pane start-up and pane handling.  Built separately, both halves are
 * byte-identical.  That is layout evidence, not a flag conflict.
 *
 * NAMES.  login and logdraw 0x13136 are COINED; chkpass and idinfo are
 * committed retscan.c's and idinfo.c's.  They are declared WORD here on
 * purpose: the ext.w after each call comes from a (BYTE) cast on the result,
 * and c068 drops that cast if the function is declared BYTE -- the same
 * property ifrange.c records.
 *
 * BYTE-IDENTICAL: 268 bytes of text, 0 masked and 0 strong mismatches, and
 * 138 bytes of data identical to the image.
 *
 * FLAGS: the base plus -@relvh -M -9 -@fold1 and as68 -c, the command line
 * the whole range was verified under; as68 -c keeps the switch's branches
 * word-sized.
 */
#include "portab.h"

#include "dialog.h"
/*
 * idinfo() returns a BYTE, but the calls here were compiled against
 * a WORD declaration; IDINFO_WORD keeps idinfo.h from declaring it BYTE.
 */
#define IDINFO_WORD
EXTERN WORD idinfo();			/* 0x14092 */

#include "commons.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "drvavail.h"
#include "dsgscr.h"
#include "dskcurr.h"
#include "eddisp.h"
#include "edinsdel.h"
#include "fileact.h"
#include "fsinit.h"
#include "idinfo.h"
#include "logdlg.h"
#include "login.h"
#include "menu.h"
#include "retscan.h"
#include "string.h"
#include "tload.h"
#include "tsave.h"

WORD login(prev)
WORD prev;
{
	WORD	item;
	WORD	res;

	TLoad(DISK_OPS, "start", TG_SCREEN);
	logdraw();
	dsgpath[0] = 0;
	nbattle = 1;
	do {
		dlgmsg("%s%s%s%s%s", " Employees: Insert an ID\n",
		    "  disk into any access\n", "  slot and press Verify.\n",
		    " Recruits: Either press\n", "  New or Orient.");
		btnbar(0);
		DLItem(LG_KEYS, DC_HIDDEN);
		item = dlgrun(0L, 0L);
		DLItem(LG_KEYS, DS_HIDDEN);
		switch (item) {
		case LG_BUTTON1:
			res = (BYTE) chkpass();
			break;
		case LG_BUTTON2:
		case LG_BUTTON3:
			res = (BYTE) idinfo();
			break;
		case LG_KEYS:
			res = 2;
			break;
		}
	} while (!res);
	Tfree(TG_SCREEN);
	return (res == 2 ? SCR_QUIT : SCR_MAIN);
}

