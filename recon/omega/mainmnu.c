/*
 * MAINMNU.C - the menu handler of the main operations screen, at 0x1f424.
 *
 * 606 bytes, one link a6,#-2 frame, no tail gap.  Its only caller is the
 * event loop of the screen at 0x1ddba (TLoad(1, "mainscr", 2) at 0x1ddc2),
 * which is arm 2 of the screen dispatcher's -T jump table at 0x3586c and
 * also that table's default; the loop is
 *
 *	nxtscr = 0;
 *	while (!nxtscr) { dlgrun(0L, dlgtab); mainmnu(); }
 *
 * at 0x1e010..0x1e034, and at 0x1e042 a negative nxtscr sends it back to
 * the repaint at 0x1ddf0.  That fixes the two magic codes used here: -1 is
 * "stay on this screen and repaint", 20 is the value the dispatcher's
 * `cmpi.w #20' at 0x2c7d0 tests to leave the game.  Everything else is a
 * screen number; the ones this file names are arms of that jump table --
 * 1 = 0x14396, 3 = 0x514a, 4 = 0x24baa (simset), 7 = 0x8c82, 11 = 0x5132,
 * 12 = 0xba6, 13 = 0x5162, 15 = 0xe21c.
 *
 * The shape is mnusel.c's documented one: sel >> 8 is the menu (asr.w #8,
 * so a signed WORD) and sel & 0xff the item.  The screen builds four menus
 * with mnubar(4, 0, 1, 2, 3) at 0x1de38, which is why the outer switch runs
 * 1..4 with no default.  Menu 1 is the Omega/desk menu and goes straight to
 * dokey(); menus 2, 3 and 4 are Employee, Simulation and Design.
 *
 * `switch ((sel = mnusel()) >> 8)' rather than an assignment followed by a
 * switch: the image shifts the returned d0 in place, with no reload of the
 * local between the store and the asr.  The inner switches do reload it,
 * which is what the separate `sel & 0xff' in each arm gives.
 *
 * The four literals land at 0x33468, 0x3346c, 0x33470 and 0x33474 -- module
 * offsets 0, 4, 8 and 12, i.e. exactly the order the delfile() calls appear
 * in below, and the whole of this module's .data.
 *
 * -W: the two (BYTE) -1 arguments keep the ext.w that -b would otherwise
 * drop, as in teamsel.c and simset.c.  Dropping it loses both ext.w's.
 */
#include "portab.h"
#include "commons.h"
#include "dokey.h"
#include "filesel.h"
#include "mainmnu.h"
#include "menu.h"
#include "mnusel.h"
#include "neweval.h"
#include "opensim.h"
#include "prnsim.h"
#include "resume.h"

VOID mainmnu()
{
	WORD	sel;

	switch ((sel = mnusel()) >> 8) {
	case MB_DESK:
		dokey(sel & 0xff);
		break;
	case MB_EMPLOYEE:
		switch (sel & 0xff) {
		case EMP_NEW:
			nxtscr = SCR_LOGIN;
			break;
		case EMP_EVAL:
			if (neweval())
				nxtscr = SCR_EVAL;
			else
				nxtscr = NX_REPAINT;
			break;
		case EMP_CONTINUE:
			if (resume(0))
				nxtscr = SCR_EVAL;
			else
				nxtscr = NX_REPAINT;
			break;
		case EMP_DELETE:
			delfile("EIP", 0L);
			nxtscr = NX_REPAINT;
			break;
		case EMP_QUIT:
			nxtscr = SCR_QUIT;
			break;
		}
		break;
	case MB_SIMULATE:
		switch (sel & 0xff) {
		case SMT_START:
			if (opensim(0))
				nxtscr = SCR_SIM;
			else
				nxtscr = NX_REPAINT;
			break;
		case SMT_CONTINUE:
			if (resume((BYTE) -1))
				nxtscr = SCR_SIM;
			else
				nxtscr = NX_REPAINT;
			break;
		case SMT_DESIGN:
			nxtscr = SCR_SIMSET;
			break;
		case SMT_PRINT:
			prnsim();
			nxtscr = NX_REPAINT;
			break;
		case SMT_DELDESIGN:
			delfile("SIM", 0L);
			nxtscr = NX_REPAINT;
			break;
		case SMT_DELSAVED:
			delfile("SIP", 0L);
			nxtscr = NX_REPAINT;
			break;
		}
		break;
	case MB_DESIGN:
		switch (sel & 0xff) {
		case DGN_TANK:
			nxtscr = SCR_DESIGN;
			break;
		case DGN_TEST:
			if (opensim((BYTE) -1))
				nxtscr = SCR_TEST;
			else
				nxtscr = NX_REPAINT;
			break;
		case DGN_FIELD:
			nxtscr = SCR_TERRAIN;
			break;
		case DGN_DUP:
			nxtscr = SCR_DUP;
			break;
		case DGN_DELETE:
			delfile("TNK", 0L);
			nxtscr = NX_REPAINT;
			break;
		}
		break;
	}
}
