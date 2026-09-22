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
#include "colours.h"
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
	TLoad(DISK_OPS, "DEBUG", TG_SCREEN);
	if (mode == SM_TEST)
		TLoad(DISK_OPS, "mainscr", TG_PANEL);
	else
		TLoad(DISK_OPS, "combat", TG_PANEL);
	Tsetmap(tmapb);
	TLoad(DISK_OPS, "TERRAIN", TG_TERRAIN);
	Tsetmap(tmapa);
	TLoad(DISK_OPS, "TANKS", TG_TANKS);
	if (scr == SCR_MAIN) {
		if (prtkind != PK_SAVEDSIM && prtkind != PK_SAVEDEVAL) {
			posclr();
			if (!batlset()) {
				beep();
				msgwait("Invalid Battlefield", 0L, 0L,
					"Any stroke to exit.");
				nxtscr = SCR_MAIN;
				goto done;
			}
			batltot = (mode == SM_EVAL) ? RS_NEVAL : nbattle;
			batlcur = 0;
		}
		simrun = (BYTE) -1;
		simstep = 0;
		varpage = 1;
	} else if (scr == SCR_BATTLE && simstat.posrow[0] < MAPSIZE)
		rstbatl();
	do {
		memset(lastval, NLASTVAL, LV_UNSET);
		setshow(0);
		Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
		if (mode == SM_TEST)
			Tdraw(AT(0), AT(0), TG_PANEL, TL_BACKDROP);
		Tdraw(AT(0), AT(0), TG_SCREEN, TL_BACKDROP);
		pnltitl(AT_FAR(-11), AT(8), 72, 0L);
		mnubar(2, MNU_DESK, (mode == SM_TEST) ? MNU_DEBUG
		    : (mode == SM_SIM) ? MNU_SIM : MNU_EVAL);
		mnuitms(RS_MENU, 1, (mode == SM_TEST) ? DB_EXIT
		    : (mode == SM_SIM) ? SN_EXIT : EV_EXIT, MA_UNCHECK);
		if (mode == SM_TEST) {
			Tdraw(AT(0), AT(0), TG_SCREEN, DBG_RULE);
			varlbls();
			txtopen(AT(26), AT_MID(8), 16, 16, CLR_WHITE);
			txtwrap(2);
		} else {
			Tdraw(AT(0), AT(0), TG_PANEL, TL_BACKDROP);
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
			Tdraw(AT_FAR(-33), AT_FAR(-24), TG_PANEL, CB_NUMBOX);
			Tdraw(AT_FAR(-26), AT_FAR(-24), TG_PANEL, CB_NUMBOX);
			Tdraw(AT_FAR(-19), AT_FAR(-24), TG_PANEL, CB_NUMBOX);
			Tdraw(AT_FAR(-12), AT_FAR(-24), TG_PANEL, CB_NUMBOX);
		}
		if (optchk(OPT_SATVIEW))
			mnuitem(RS_MENU, (simmode == SM_SIM) ? SN_SATVIEW
			    : (simmode == SM_EVAL) ? EV_SATVIEW : DB_SATVIEW,
			    MA_CHECK);
		else if (!optchk(OPT_NOGRAPH) && simmode != SM_TEST)
			mnuitem(RS_MENU, (simmode == SM_SIM) ? SN_GRAPHICS
			    : EV_GRAPHICS, MA_CHECK);
		if (simmode == SM_SIM && optchk(OPT_NUMBERS))
			mnuitem(RS_MENU, SN_NUMBERS, MA_CHECK);
		mnuitem(RS_MENU, (simmode == SM_SIM) ? SN_SOUND : EV_SOUND,
		    MA_CHECK);
		if (mode == SM_TEST) {
			if (!varpage)
				mnuitem(RS_MENU, DB_TRACE, MA_CHECK);
			if (simstep)
				mnuitem(RS_MENU, DB_STEP, MA_CHECK);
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
	prtkind = PK_NONE;
	Tfree(TG_TANKS);
	Tfree(TG_TERRAIN);
	if (mode == SM_TEST)
		Tfree(TG_PANEL);
	else
		Tfree(TG_PANEL);
	Tfree(TG_SCREEN);
	return (nxtscr);
}
