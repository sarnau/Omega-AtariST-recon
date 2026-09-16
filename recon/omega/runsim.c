/*
 * RUNSIM.C - the battle simulation screen, at 0x04a62..0x05132 (1744 bytes).
 *
 * runsim(scr, mode) takes the previous screen and the simulation mode
 * (1, 2 or 3; 3 is the one with the variable pane and the Next/Prev
 * buttons) and returns nxtscr.  Its callers are the three forwarders at
 * 0x5132 (mode 3), 0x514a (mode 2) and 0x5162 (mode 1).
 *
 * NAMES.  COINED: runsim, pgstep, simchar, simidle, rdscan.
 * batmenu 0x517a is batmenu.c's, txtwrap 0x3806 txtpane.c's.  0xbb34 is varproc.c's varproc.  simmenu was avoided: simset.c already uses it for
 * 0x25a64.  Ghidra leads: Run_Simulation, Log_set_wrap_indent,
 * CSM_menu_handler, CTM_select_var_page, SIM_keyboard_handler,
 * SIM_dialog_idle, CTM_varpage_edit_callback, fileio_read_scantbl_dat.
 *
 * .data: gaugreg, lampx and lampy at 0x3104c (statdrw.c's and setbatl.c's
 * names), then the 130 bytes of literals at 0x31076..0x310f8.  "SIP" and
 * "EIP" follow at 0x310f8 and are not this function's, so the source file
 * most likely continues past 0x5132.
 *
 * FLAGS: the base plus c168 -Q (each constant ?: argument is loaded into d0
 * before it is pushed).
 */
#include "portab.h"
#include "batlset.h"
#include "batmenu.h"
#include "commons.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgtone.h"
#include "drwdisp.h"
#include "fileact.h"
#include "mainscr.h"
#include "menu.h"
#include "mnubar.h"
#include "mnuitem.h"
#include "mnuitms.h"
#include "msgwait.h"
#include "omega.h"
#include "optchk.h"
#include "pgstep.h"
#include "pnltitl.h"
#include "rdscan.h"
#include "rstbatl.h"
#include "runsim.h"
#include "scrdiss.h"
#include "shwcode.h"
#include "simchar.h"
#include "simexec.h"
#include "statdrw.h"
#include "string.h"
#include "tdraw.h"
#include "tlib.h"
#include "tload.h"
#include "tnkdist.h"
#include "tnkrec.h"
#include "tsave.h"
#include "txtpane.h"
#include "varproc.h"

/*
 * 0x3104c..0x31075, in front of this file's literals: the battle-status
 * panel's tables, used by statdrw.c (drwgaug's registers, 0x60b6) and
 * setbatl.c (drwlamp's offsets, 0x5dc4, 0x5dde).  Those files link after
 * this one, and the bytes sit between grpwcb.c's literals and runsim's,
 * so this file -- which runs on past 0x5132 -- defines them.
 */
BYTE gaugreg[] = {			/* 0x3104c */
	R_FUELLEVEL, R_INTDAMAGE, R_ARMORDAMAGE, R_TREADDAMAGE, R_SCANDAMAGE,
	R_WEAPDAMAGE
};
WORD lampx[] = { 0, 3, 3, 3, 0, -3, -3, -3, 0 };		/* 0x31052 */
WORD lampy[] = { 0, -3, 0, 3, 3, 3, 0, -3, -3 };		/* 0x31064 */

WORD runsim(scr, mode)
WORD scr, mode;
{
	simmode = mode;
	fileproc(1, "scantbl.dat", 0, rdscan);
	TLoad(1, "DEBUG", 1);
	if (mode == 3)
		TLoad(1, "mainscr", 2);
	else
		TLoad(1, "combat", 2);
	Tsetmap(tmapb);
	TLoad(1, "TERRAIN", 3);
	Tsetmap(tmapa);
	TLoad(1, "TANKS", 4);
	if (scr == 2) {
		if (prtkind != 6 && prtkind != 7) {
			posclr();
			if (!batlset()) {
				beep();
				msgwait("Invalid Battlefield", 0L, 0L,
					"Any stroke to exit.");
				nxtscr = 2;
				goto done;
			}
			batltot = (mode == 2) ? 10 : nbattle;
			batlcur = 0;
		}
		simrun = (BYTE) -1;
		simstep = 0;
		varpage = 1;
	} else if (scr == 14 && simstat.posrow[0] < 64)
		rstbatl();
	do {
		memset(lastval, 18, 127);
		setshow(0);
		Tdraw(8000, 8000, 0, 41);
		if (mode == 3)
			Tdraw(8000, 8000, 2, 0);
		Tdraw(8000, 8000, 1, 0);
		pnltitl(9989, 8008, 72, 0L);
		mnubar(2, 0, (mode == 3) ? 9 : (mode == 1) ? 13 : 4);
		mnuitms(2, 1, (mode == 3) ? 8 : (mode == 1) ? 9 : 5, MA_UNCHECK);
		if (mode == 3) {
			Tdraw(8000, 8000, 1, 1);
			varlbls();
			txtopen(8026, 12008, 16, 16, 1);
			txtwrap(2);
		} else {
			Tdraw(8000, 8000, 2, 0);
			pnltitl(8014, 12016, 12, "F");
			pnltitl(8022, 12016, 12, "I");
			pnltitl(8028, 12016, 12, "A");
			pnltitl(8034, 12016, 12, "T");
			pnltitl(8040, 12016, 12, "S");
			pnltitl(8046, 12016, 12, "W");
			pnltitl(8054, 12028, 40, "SL DS LD");
			pnltitl(8066, 12040, 12, "T");
			pnltitl(8073, 12040, 12, "B");
			pnltitl(8080, 12040, 12, "S");
			pnltitl(8087, 12040, 12, "A");
			Tdraw(9967, 9976, 2, 2);
			Tdraw(9974, 9976, 2, 2);
			Tdraw(9981, 9976, 2, 2);
			Tdraw(9988, 9976, 2, 2);
		}
		if (optchk(2))
			mnuitem(2, (simmode == 1) ? 4 : (simmode == 2) ? 1 : 2, MA_CHECK);
		else if (!optchk(1) && simmode != 3)
			mnuitem(2, (simmode == 1) ? 6 : 2, MA_CHECK);
		if (simmode == 1 && optchk(128))
			mnuitem(2, 5, MA_CHECK);
		mnuitem(2, (simmode == 1) ? 7 : 3, MA_CHECK);
		if (mode == 3) {
			if (!varpage)
				mnuitem(2, 5, MA_CHECK);
			if (simstep)
				mnuitem(2, 6, MA_CHECK);
		}
		statdrw();
		drwdisp();
		dlgnew();
		dlgadd(DI_PROC, dlgnul, DS_EXIT,
		       DI_PROC, tnkinfo,
		       DI_KEY, simchar, DA_END);
		if (mode == 3)
			dlgadd(DI_BUTTON, 9994, 9928, "Next",
			       DA_IMG, IMG_SHORT, DA_COLOR, INK_LABEL,
			       DA_CALL, pgstep, DA_KEY, '[',
			       DI_BUTTON, 9994, 9968, "Prev",
			       DA_IMG, IMG_SHORT, DA_COLOR, INK_LABEL,
			       DA_CALL, pgstep, DA_KEY, ']',
			       DI_AREA, 8014, 12008, 76, 65, DS_ALT,
			       DA_CALL, varproc, DA_END);
		nxtscr = 0;
		while (!nxtscr) {
			dlgrun(0L, simidle);
			batmenu();
		}
	} while (nxtscr < 0);
	simstop();
done:
	prtkind = 0;
	Tfree(4);
	Tfree(3);
	if (mode == 3)
		Tfree(2);
	else
		Tfree(2);
	Tfree(1);
	return (nxtscr);
}
