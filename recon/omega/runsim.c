/*
 * RUNSIM.C - the battle simulation screen, at 0x04a62..0x05132 (1744 bytes).
 *
 * runsim(scr, mode) takes the previous screen and the simulation mode
 * (SM_SIM, SM_EVAL or SM_TEST, commons.h; the test run is the one with the
 * variable pane and the Next/Prev buttons) and returns nxtscr.  Its callers
 * are the three forwarders at 0x5132 (SM_TEST), 0x514a (SM_EVAL) and
 * 0x5162 (SM_SIM).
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
#include "coords.h"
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
	TLoad(1, "DEBUG", TG_SCREEN);
	if (mode == SM_TEST)
		TLoad(1, "mainscr", TG_PANEL);
	else
		TLoad(1, "combat", TG_PANEL);
	Tsetmap(tmapb);
	TLoad(1, "TERRAIN", TG_TERRAIN);
	Tsetmap(tmapa);
	TLoad(1, "TANKS", TG_TANKS);
	if (scr == SCR_MAIN) {
		if (prtkind != 6 && prtkind != 7) {
			posclr();
			if (!batlset()) {
				beep();
				msgwait("Invalid Battlefield", 0L, 0L,
					"Any stroke to exit.");
				nxtscr = SCR_MAIN;
				goto done;
			}
			batltot = (mode == SM_EVAL) ? 10 : nbattle;
			batlcur = 0;
		}
		simrun = (BYTE) -1;
		simstep = 0;
		varpage = 1;
	} else if (scr == SCR_BATTLE && simstat.posrow[0] < 64)
		rstbatl();
	do {
		memset(lastval, 18, 127);
		setshow(0);
		Tdraw(AT(0), AT(0), TG_ALWAYS, 41);
		if (mode == SM_TEST)
			Tdraw(AT(0), AT(0), TG_PANEL, 0);
		Tdraw(AT(0), AT(0), TG_SCREEN, 0);
		pnltitl(AT_FAR(-11), AT(8), 72, 0L);
		mnubar(2, 0,
		    (mode == SM_TEST) ? 9 : (mode == SM_SIM) ? 13 : 4);
		mnuitms(2, 1, (mode == SM_TEST) ? 8 : (mode == SM_SIM) ? 9 : 5,
		    MA_UNCHECK);
		if (mode == SM_TEST) {
			Tdraw(AT(0), AT(0), TG_SCREEN, 1);
			varlbls();
			txtopen(AT(26), AT_MID(8), 16, 16, 1);
			txtwrap(2);
		} else {
			Tdraw(AT(0), AT(0), TG_PANEL, 0);
			pnltitl(AT(14), AT_MID(16), 12, "F");
			pnltitl(AT(22), AT_MID(16), 12, "I");
			pnltitl(AT(28), AT_MID(16), 12, "A");
			pnltitl(AT(34), AT_MID(16), 12, "T");
			pnltitl(AT(40), AT_MID(16), 12, "S");
			pnltitl(AT(46), AT_MID(16), 12, "W");
			pnltitl(AT(54), AT_MID(28), 40, "SL DS LD");
			pnltitl(AT(66), AT_MID(40), 12, "T");
			pnltitl(AT(73), AT_MID(40), 12, "B");
			pnltitl(AT(80), AT_MID(40), 12, "S");
			pnltitl(AT(87), AT_MID(40), 12, "A");
			Tdraw(AT_FAR(-33), AT_FAR(-24), TG_PANEL, 2);
			Tdraw(AT_FAR(-26), AT_FAR(-24), TG_PANEL, 2);
			Tdraw(AT_FAR(-19), AT_FAR(-24), TG_PANEL, 2);
			Tdraw(AT_FAR(-12), AT_FAR(-24), TG_PANEL, 2);
		}
		if (optchk(2))
			mnuitem(2, (simmode == SM_SIM) ? 4
			    : (simmode == SM_EVAL) ? 1 : 2, MA_CHECK);
		else if (!optchk(1) && simmode != SM_TEST)
			mnuitem(2, (simmode == SM_SIM) ? 6 : 2, MA_CHECK);
		if (simmode == SM_SIM && optchk(128))
			mnuitem(2, 5, MA_CHECK);
		mnuitem(2, (simmode == SM_SIM) ? 7 : 3, MA_CHECK);
		if (mode == SM_TEST) {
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
		if (mode == SM_TEST)
			dlgadd(DI_BUTTON, AT_FAR(-6), AT_FAR(-72), "Next",
			       DA_IMG, IMG_SHORT, DA_COLOR, INK_LABEL,
			       DA_CALL, pgstep, DA_KEY, '[',
			       DI_BUTTON, AT_FAR(-6), AT_FAR(-32), "Prev",
			       DA_IMG, IMG_SHORT, DA_COLOR, INK_LABEL,
			       DA_CALL, pgstep, DA_KEY, ']',
			       DI_AREA, AT(14), AT_MID(8), RS_VARSH, RS_VARSW,
			       DS_ALT, DA_CALL, varproc, DA_END);
		nxtscr = NX_STAY;
		while (!nxtscr) {
			dlgrun(0L, simidle);
			batmenu();
		}
	} while (nxtscr < 0);
	simstop();
done:
	prtkind = 0;
	Tfree(TG_TANKS);
	Tfree(TG_TERRAIN);
	if (mode == SM_TEST)
		Tfree(TG_PANEL);
	else
		Tfree(TG_PANEL);
	Tfree(TG_SCREEN);
	return (nxtscr);
}
