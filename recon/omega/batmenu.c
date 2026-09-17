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
	key = (sel & 0xff) + (simmode << 4);
	switch (sel >> 8) {
	case 1:
		dokey(sel & 0xff);
		break;
	case 2:
		switch (key) {
		case 17:
		case 49:
			rstbatl();
			drwdisp();
			statdrw();
			break;
		case 18:
			setbatl();
			nxtscr = NX_REDIALOG;
			break;
		case 19:
			nxtscr = SCR_BATTLE;
			if (!optchk(2)) {
				break;
			}
		case 20:
		case 33:
		case 50:
			if (optchk(2)) {
				optset(2, 0);
				optset(1, 0);
				mnuitem(2, key & 15, MA_UNCHECK);
				seltank(curtank, (BYTE) -1);
			} else {
				optset(2, (BYTE) -1);
				optset(1, (BYTE) -1);
				mnuitem(2, key & 15, MA_CHECK);
				drwdisp();
			}
			if (simmode != SM_TEST)
				mnuitem(2, simmode == SM_SIM ? 6 : 2,
				    MA_CHECK);
			break;
		case 21:
			if (optchk(128)) {
				optset(128, 0);
				mnuitem(2, 5, MA_UNCHECK);
			} else {
				optset(128, (BYTE) -1);
				mnuitem(2, 5, MA_CHECK);
			}
			drwdisp();
			break;
		case 22:
		case 34:
			if (optchk(2) || !optchk(1)) {
				optset(2, 0);
				optset(1, (BYTE) -1);
				mnuitem(2, key & 15, MA_UNCHECK);
				mnuitem(2, simmode == SM_SIM ? 4 : 1,
				    MA_UNCHECK);
				drwdisp();
			} else {
				optset(1, 0);
				mnuitem(2, key & 15, MA_CHECK);
				seltank(curtank, (BYTE) -1);
			}
			break;
		case 23:
		case 35:
		case 51:
			mnuitem(2, key & 15, mnuqry(2, key & 15, MA_CHECK) ? MA_UNCHECK : MA_CHECK);
			break;
		case 53:
			mnuitem(2, 5, mnuqry(2, 5, MA_CHECK) ? MA_UNCHECK : MA_CHECK);
			if (mnuqry(2, 5, MA_CHECK)) {
				savpage = varpage;
				varpage = 0;
			} else if (!varpage)
				varpage = savpage;
			dlgeach(RS_NEXT, RS_PREV,
			    varpage ? DC_DISABLED : DS_DISABLED);
			varlbls();
			break;
		case 54:
			mnuitem(2, 6, mnuqry(2, 6, MA_CHECK) ? MA_UNCHECK : MA_CHECK);
			if (mnuqry(2, 6, MA_CHECK)) {
				if (simrun)
					simstep = (BYTE) -1;
			} else if (simstep) {
				simstep = 0;
				simrun = (BYTE) -1;
			}
			break;
		case 24:
		case 36:
			if (selsave(simmode == SM_SIM ? "SIP" : "EIP", name)) {
				strcpy(simname, name);
				prtkind = simmode == SM_SIM ? 6 : 7;
				fileact(2, simname, 4, wrtbatl, (BYTE) -1);
			}
			nxtscr = NX_REPAINT;
			break;
		case 25:
		case 37:
		case 56:
			nxtscr = SCR_MAIN;
			break;
		default:
			;
		}
		break;
	}
}
