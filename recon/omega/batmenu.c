/*
 * BATMENU.C - the three battle screens' entry points and their menu
 * handler, at 0x05132..0x05636 (1284 bytes), and 90 bytes of .data at
 * 0x310f8: "SIP", "EIP", then batmenu's -T jump table (c068 -L keeps the
 * table after the literals, as the image has it).
 *
 *   0x05132  tstscr    24  screen 11: runsim(n, 3), the test run
 *   0x0514a  evlscr    24  screen 3:  runsim(n, 2), the evaluation
 *   0x05162  simscr    24  screen 13: runsim(n, 1), the simulation
 *   0x0517a  batmenu 1212  the battle screens' menu handler
 *
 * batmenu switches on item + (simmode << 4): restart, number of battles,
 * the display options with their check marks, the variable page, single
 * step, "save battle in progress" (SIP/EIP through wrtbatl) and exit.
 *
 * NAMES.  COINED: tstscr, evlscr, simscr, batmenu, setbatl 0x5bba
 * (provisional), savpage 0x390e0.  runsim 0x4a62 is runsim.c's; wrtbatl,
 * rstbatl, statdrw and varlbls are their defining modules'.
 *
 * FLAGS: c068 -s -T -L; c168 the base plus -W -Q; as68 -D.  The empty
 * `default: ;' and the braced `{ break; }' are what the bytes need.
 */
#include "portab.h"
#include "batmenu.h"
#include "commons.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "dokey.h"
#include "drwdisp.h"
#include "fileact.h"
#include "filesel.h"
#include "menu.h"
#include "mnuitem.h"
#include "mnuqry.h"
#include "mnusel.h"
#include "optchk.h"
#include "optset.h"
#include "rstbatl.h"
#include "runsim.h"
#include "seltank.h"
#include "setbatl.h"
#include "shwcode.h"
#include "statdrw.h"
#include "string.h"

WORD tstscr(n)
WORD n;
{
	return (runsim(n, SM_TEST));
}

WORD evlscr(n)
WORD n;
{
	return (runsim(n, SM_EVAL));
}

WORD simscr(n)
WORD n;
{
	return (runsim(n, SM_SIM));
}

VOID batmenu()
{
	WORD	sel;
	WORD	key;
	BYTE	name[80];

	sel = mnusel();
	key = RS_KEY(simmode, sel & 0xff);
	switch (sel >> 8) {
	case 1:
		dokey(sel & 0xff);
		break;
	case RS_MENU:
		switch (key) {
		case RS_KEY(SM_SIM, SN_RESTART):
		case RS_KEY(SM_TEST, DB_RESTART):
			rstbatl();
			drwdisp();
			statdrw();
			break;
		case RS_KEY(SM_SIM, SN_BATTLES):
			setbatl();
			nxtscr = NX_REDIALOG;
			break;
		case RS_KEY(SM_SIM, SN_POSITION):
			nxtscr = SCR_BATTLE;
			if (!optchk(OPT_SATVIEW)) {
				break;
			}
		case RS_KEY(SM_SIM, SN_SATVIEW):
		case RS_KEY(SM_EVAL, EV_SATVIEW):
		case RS_KEY(SM_TEST, DB_SATVIEW):
			if (optchk(OPT_SATVIEW)) {
				optset(OPT_SATVIEW, 0);
				optset(OPT_NOGRAPH, 0);
				mnuitem(RS_MENU, RS_ITEM(key), MA_UNCHECK);
				seltank(curtank, (BYTE) -1);
			} else {
				optset(OPT_SATVIEW, (BYTE) -1);
				optset(OPT_NOGRAPH, (BYTE) -1);
				mnuitem(RS_MENU, RS_ITEM(key), MA_CHECK);
				drwdisp();
			}
			if (simmode != SM_TEST)
				mnuitem(RS_MENU, simmode == SM_SIM
				    ? SN_GRAPHICS : EV_GRAPHICS, MA_CHECK);
			break;
		case RS_KEY(SM_SIM, SN_NUMBERS):
			if (optchk(OPT_NUMBERS)) {
				optset(OPT_NUMBERS, 0);
				mnuitem(RS_MENU, SN_NUMBERS, MA_UNCHECK);
			} else {
				optset(OPT_NUMBERS, (BYTE) -1);
				mnuitem(RS_MENU, SN_NUMBERS, MA_CHECK);
			}
			drwdisp();
			break;
		case RS_KEY(SM_SIM, SN_GRAPHICS):
		case RS_KEY(SM_EVAL, EV_GRAPHICS):
			if (optchk(OPT_SATVIEW) || !optchk(OPT_NOGRAPH)) {
				optset(OPT_SATVIEW, 0);
				optset(OPT_NOGRAPH, (BYTE) -1);
				mnuitem(RS_MENU, RS_ITEM(key), MA_UNCHECK);
				mnuitem(RS_MENU, simmode == SM_SIM ? SN_SATVIEW
				    : EV_SATVIEW, MA_UNCHECK);
				drwdisp();
			} else {
				optset(OPT_NOGRAPH, 0);
				mnuitem(RS_MENU, RS_ITEM(key), MA_CHECK);
				seltank(curtank, (BYTE) -1);
			}
			break;
		case RS_KEY(SM_SIM, SN_SOUND):
		case RS_KEY(SM_EVAL, EV_SOUND):
		case RS_KEY(SM_TEST, DB_SOUND):
			mnuitem(RS_MENU, RS_ITEM(key),
			    mnuqry(RS_MENU, RS_ITEM(key), MA_CHECK)
			    ? MA_UNCHECK : MA_CHECK);
			break;
		case RS_KEY(SM_TEST, DB_TRACE):
			mnuitem(RS_MENU, DB_TRACE,
			    mnuqry(RS_MENU, DB_TRACE, MA_CHECK) ? MA_UNCHECK
			    : MA_CHECK);
			if (mnuqry(RS_MENU, DB_TRACE, MA_CHECK)) {
				savpage = varpage;
				varpage = 0;
			} else if (!varpage)
				varpage = savpage;
			dlgeach(RS_NEXT, RS_PREV,
			    varpage ? DC_DISABLED : DS_DISABLED);
			varlbls();
			break;
		case RS_KEY(SM_TEST, DB_STEP):
			mnuitem(RS_MENU, DB_STEP,
			    mnuqry(RS_MENU, DB_STEP, MA_CHECK) ? MA_UNCHECK
			    : MA_CHECK);
			if (mnuqry(RS_MENU, DB_STEP, MA_CHECK)) {
				if (simrun)
					simstep = (BYTE) -1;
			} else if (simstep) {
				simstep = 0;
				simrun = (BYTE) -1;
			}
			break;
		case RS_KEY(SM_SIM, SN_SAVE):
		case RS_KEY(SM_EVAL, EV_SAVE):
			if (selsave(simmode == SM_SIM ? "SIP" : "EIP", name)) {
				strcpy(simname, name);
				prtkind = simmode == SM_SIM ? PK_SAVEDSIM
				    : PK_SAVEDEVAL;
				fileact(DISK_USER, simname, FA_CREATE, wrtbatl,
				    (BYTE) -1);
			}
			nxtscr = NX_REPAINT;
			break;
		case RS_KEY(SM_SIM, SN_EXIT):
		case RS_KEY(SM_EVAL, EV_EXIT):
		case RS_KEY(SM_TEST, DB_EXIT):
			nxtscr = SCR_MAIN;
			break;
		default:
			;
		}
		break;
	}
}
