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
#include "menu.h"
#include "string.h"

EXTERN VOID txtopen();			/* 0x3750 -- open the scrolling text pane */
EXTERN VOID txtwrap();			/* 0x3806 -- indent after a wrapped line */
EXTERN VOID batmenu();			/* 0x517a -- the screen's menu handler */
EXTERN WORD pgstep();			/* 0x5636 -- Next/Prev variable page */
EXTERN WORD simchar();			/* 0x56f0 -- the screen's key handler */
EXTERN WORD simidle();			/* 0x5936 -- the dialog idle step */
EXTERN WORD rdscan();			/* 0x5a5a -- read scantbl.dat */
EXTERN VOID statdrw();			/* 0x6024 */
EXTERN VOID rstbatl();			/* 0x6632 */
EXTERN VOID varlbls();			/* 0xb1d0 */
EXTERN WORD varproc();			/* 0xbb34 -- varproc.c: the register list's item procedure */
EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN VOID Tsetmap();			/* 0x15fe6 */
EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID posclr();			/* 0x1c0f6 */
EXTERN VOID batlset();			/* 0x1c120 */
EXTERN VOID simstop();			/* 0x1c48e */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN WORD optchk();			/* 0x202ac */
EXTERN VOID drwdisp();			/* 0x2167c */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN VOID mnuitms();			/* 0x22778 */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID mnubar();			/* 0x237a8 */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN VOID msgwait();			/* 0x23b68 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID fileproc();			/* 0x2cc86 */
EXTERN VOID beep();			/* 0x2cfac */

EXTERN BYTE tmapa[];			/* 0x357f2 */
EXTERN BYTE tmapb[];			/* 0x35802 */
EXTERN BYTE lastval[];			/* 0x38f04 */
EXTERN BYTE simrun;			/* 0x38f18 */
EXTERN BYTE simstep;			/* 0x38f1c */
EXTERN WORD prtkind;			/* 0x38f8e */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN WORD nbattle;			/* 0x390dc */
EXTERN WORD batlcur;			/* 0x39134 */
EXTERN WORD batltot;			/* 0x39140 */
EXTERN WORD simmode;			/* 0x3927a */
EXTERN BYTE posrow[];			/* 0x392ba */
EXTERN WORD varpage;			/* 0x39f0c */

/*
 * 0x3104c..0x31075, in front of this file's literals: the battle-status
 * panel's tables, used by statdrw.c (drwgaug's registers, 0x60b6) and
 * setbatl.c (drwlamp's offsets, 0x5dc4, 0x5dde).  Those files link after
 * this one, and the bytes sit between grpwcb.c's literals and runsim's,
 * so this file -- which runs on past 0x5132 -- defines them.
 */
BYTE gaugreg[] = { 0x12, 0x11, 0x19, 0x18, 0x04, 0x1c };	/* 0x3104c */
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
	} else if (scr == 14 && posrow[0] < 64)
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
		dlgadd(8, dlgnul, 20, 8, tnkinfo, 7, simchar, 0);
		if (mode == 3)
			dlgadd(1, 9994, 9928, "Next", 37, 42, 38, 209, 34, pgstep,
			       32, 91,
			       1, 9994, 9968, "Prev", 37, 42, 38, 209, 34, pgstep,
			       32, 93,
			       5, 8014, 12008, 76, 65, 22, 34, varproc, 0);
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
