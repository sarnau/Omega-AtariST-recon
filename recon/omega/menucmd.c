/*
 * MENUCMD.C - the program editor's menu-bar dispatcher, at 0x09ad0..0x0a08a.
 *
 * 1466 bytes, one link a6,#-82 frame, no tail gap.  Called with the calling
 * screen's number by dsgscr.c (0x8ef0), chasscr.c (0xa578), edsrdlg.c and
 * edtloop.c (menucmd(9)).  sel >> 8 is the menu: 1 the desk menu (dokey),
 * 2 the design (.DSN) file menu, 3 Edit, 4 the capsule (.CAP) file menu.
 * A menu item that names the screen already running becomes -1 (repaint).
 * The .data is the eleven literals at 0x319ae..0x31a1c.
 *
 * NAMES.  edundo 0x91d2, edcopyc 0x9258, edcut 0x92cc, edpaste 0x9308,
 * edclear 0x9362, edselal 0x93a6, ednew 0x9498 and edopen 0x9522 are
 * edcmds.c's; rdsrc 0xff9e is editscr.c's.  COINED: chksave 0x2c910 (the
 * savechg query, then newsim or capsave by prtkind), dsnprnt 0x975c,
 * capopen 0x99c4, capsave 0x9a02, capnew 0x9a48, capprnt 0x9a80.
 *
 * BOUNDARY with chasscr.c at 0x0a08a: no flag conflict -- the two concatenate
 * byte-identically under the union of their flags, and this file's literals
 * end where chasscr.c's begin.  Weak evidence; kept as two files.
 *
 * dsnprnt and the cap* names are dsnprnt.c's, the defining module, which kept
 * the spellings coined here.
 *
 * -W keeps the ext.w on fileact's (BYTE) -1; -Q routes the ?: argument of
 * mnuitem through d0; as68 -c keeps the case bodies' word branches.
 */
#include "portab.h"
#include "chksave.h"
#include "commons.h"
#include "dlgtone.h"
#include "dokey.h"
#include "dsgscr.h"
#include "dsnprnt.h"
#include "edcmds.h"
#include "editscr.h"
#include "edsel.h"
#include "fileact.h"
#include "filesel.h"
#include "menu.h"
#include "menucmd.h"
#include "mnuitem.h"
#include "mnuqry.h"
#include "mnusel.h"
#include "msgwait.h"
#include "newsim.h"
#include "path.h"
#include "prnask.h"
#include "string.h"

VOID menucmd(scr)
WORD scr;
{
	WORD	sel;
	BYTE	name[80];

	sel = mnusel();
	switch (sel >> 8) {
	case 1:
		dokey(sel & 0xff);
		break;
	case 2:
		switch (sel & 0xff) {
		case 1:
			if (chksave()) {
				if (selsave("DSN", name)) {
					strcpy(simname, name);
					strcpy(dsgpath, name);
					prtkind = 1;
					ednew();
					nxtscr = SCR_CHASSIS;
				} else
					nxtscr = NX_REPAINT;
			} else
				nxtscr = NX_REDIALOG;
			break;
		case 2:
			if (chksave()) {
				if (selopen("DSN", name)) {
					strcpy(simname, name);
					strcpy(dsgpath, name);
					prtkind = 1;
					if (edopen())
						nxtscr = SCR_EDITOR;
					else
						nxtscr = SCR_DESIGN;
				} else
					nxtscr = NX_REPAINT;
			} else
				nxtscr = NX_REDIALOG;
			break;
		case 3:
			newsim();
			break;
		case 4:
			if (selsave("DSN", name)) {
				strcpy(simname, name);
				strcpy(dsgpath, name);
				getname(name, name);
				strcpy(cybdsgn.cybname, name);
				newsim();
			}
			nxtscr = NX_REPAINT;
			break;
		case 5:
			nxtscr = SCR_CHASSIS;
			break;
		case 6:
			nxtscr = SCR_EDITOR;
			break;
		case 7:
			nxtscr = SCR_AUTH;
			break;
		case 8:
			if (prnask(cybdsgn.cybname))
				dsnprnt();
			nxtscr = NX_REDIALOG;
			break;
		case 9:
			delfile("DSN", name);
			if (prtkind == 1 && stricmp(name, simname))
				edchg = -1;
			nxtscr = NX_REPAINT;
			break;
		case 10:
			if (chksave()) {
				nxtscr = SCR_MAIN;
				prtkind = 0;
			} else
				nxtscr = NX_REDIALOG;
			break;
		}
		break;
	case 3:
		switch (sel & 0xff) {
		case 1:
			edundo();
			break;
		case 3:
			edcut();
			break;
		case 4:
			edcopyc();
			break;
		case 5:
			if (!edpaste())
				beep();
			break;
		case 6:
			edclear();
			break;
		case 8:
			edselal();
			break;
		case 10:
			mnuitem(3, 10, mnuqry(3, 10, MA_CHECK) ? MA_UNCHECK : MA_CHECK);
			break;
		}
		break;
	case 4:
		switch (sel & 0xff) {
		case 1:
			if (chksave()) {
				if (selsave("CAP", name)) {
					strcpy(simname, name);
					prtkind = 2;
					capnew();
					nxtscr = SCR_EDITOR;
				} else
					nxtscr = NX_REPAINT;
			} else
				nxtscr = NX_REDIALOG;
			break;
		case 2:
			if (chksave()) {
				if (selopen("CAP", name)) {
					strcpy(simname, name);
					prtkind = 2;
					capopen();
					nxtscr = SCR_EDITOR;
				} else
					nxtscr = NX_REPAINT;
			} else
				nxtscr = NX_REDIALOG;
			break;
		case 3:
			if (selopen("CAP", name)) {
				edsel(1);
				if (fileact(2, name, 0, rdsrc, (BYTE) -1)) {
					edsel(0);
					if (!edpaste())
						msgwait("ERROR: Out of Memory",
							"Unable to Load Capsule", 0L,
							"Any Key to Continue");
				} else
					edsel(0);
			}
			nxtscr = NX_REPAINT;
			break;
		case 4:
			if (selsave("CAP", name)) {
				strcpy(simname, name);
				capsave();
			}
			nxtscr = NX_REPAINT;
			break;
		case 5:
			nxtscr = SCR_VERIFY;
			break;
		case 6:
			delfile("CAP", name);
			if (prtkind == 2 && stricmp(name, simname))
				edchg = -1;
			nxtscr = NX_REPAINT;
			break;
		case 7:
			if (prnask("Capsule"))
				capprnt();
			nxtscr = NX_REDIALOG;
			break;
		}
		break;
	}
	if (nxtscr == scr)
		nxtscr = NX_REPAINT;
}
