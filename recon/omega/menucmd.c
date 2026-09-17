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
#include "editor.h"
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
	case MB_DESK:
		dokey(sel & 0xff);
		break;
	case MB_CYBERTANK:
		switch (sel & 0xff) {
		case CYB_NEW:
			if (chksave()) {
				if (selsave("DSN", name)) {
					strcpy(simname, name);
					strcpy(dsgpath, name);
					prtkind = PK_DESIGN;
					ednew();
					nxtscr = SCR_CHASSIS;
				} else
					nxtscr = NX_REPAINT;
			} else
				nxtscr = NX_REDIALOG;
			break;
		case CYB_LOAD:
			if (chksave()) {
				if (selopen("DSN", name)) {
					strcpy(simname, name);
					strcpy(dsgpath, name);
					prtkind = PK_DESIGN;
					if (edopen())
						nxtscr = SCR_EDITOR;
					else
						nxtscr = SCR_DESIGN;
				} else
					nxtscr = NX_REPAINT;
			} else
				nxtscr = NX_REDIALOG;
			break;
		case CYB_SAVE:
			newsim();
			break;
		case CYB_SAVEAS:
			if (selsave("DSN", name)) {
				strcpy(simname, name);
				strcpy(dsgpath, name);
				getname(name, name);
				strcpy(cybdsgn.cybname, name);
				newsim();
			}
			nxtscr = NX_REPAINT;
			break;
		case CYB_CHASSIS:
			nxtscr = SCR_CHASSIS;
			break;
		case CYB_AI:
			nxtscr = SCR_EDITOR;
			break;
		case CYB_AUTHORIZE:
			nxtscr = SCR_AUTH;
			break;
		case CYB_PRINT:
			if (prnask(cybdsgn.cybname))
				dsnprnt();
			nxtscr = NX_REDIALOG;
			break;
		case CYB_DELETE:
			delfile("DSN", name);
			if (prtkind == PK_DESIGN && stricmp(name, simname))
				edchg = -1;
			nxtscr = NX_REPAINT;
			break;
		case CYB_EXIT:
			if (chksave()) {
				nxtscr = SCR_MAIN;
				prtkind = PK_NONE;
			} else
				nxtscr = NX_REDIALOG;
			break;
		}
		break;
	case MB_CAPEDIT:
		switch (sel & 0xff) {
		case CED_UNDO:
			edundo();
			break;
		case CED_CUT:
			edcut();
			break;
		case CED_COPY:
			edcopyc();
			break;
		case CED_PASTE:
			if (!edpaste())
				beep();
			break;
		case CED_CLEAR:
			edclear();
			break;
		case CED_SELALL:
			edselal();
			break;
		case CED_EXPAND:
			mnuitem(MB_CAPEDIT, CED_EXPAND,
			    mnuqry(MB_CAPEDIT, CED_EXPAND, MA_CHECK)
			    ? MA_UNCHECK : MA_CHECK);
			break;
		}
		break;
	case MB_CAPSULE:
		switch (sel & 0xff) {
		case CAP_NEW:
			if (chksave()) {
				if (selsave("CAP", name)) {
					strcpy(simname, name);
					prtkind = PK_CAPSULE;
					capnew();
					nxtscr = SCR_EDITOR;
				} else
					nxtscr = NX_REPAINT;
			} else
				nxtscr = NX_REDIALOG;
			break;
		case CAP_LOAD:
			if (chksave()) {
				if (selopen("CAP", name)) {
					strcpy(simname, name);
					prtkind = PK_CAPSULE;
					capopen();
					nxtscr = SCR_EDITOR;
				} else
					nxtscr = NX_REPAINT;
			} else
				nxtscr = NX_REDIALOG;
			break;
		case CAP_INCLUDE:
			if (selopen("CAP", name)) {
				edsel(EB_CLIP);
				if (fileact(DISK_USER, name, FA_READ, rdsrc,
				    (BYTE) -1)) {
					edsel(EB_TEXT);
					if (!edpaste())
						msgwait("ERROR: Out of Memory",
							"Unable to Load Capsule", 0L,
							"Any Key to Continue");
				} else
					edsel(EB_TEXT);
			}
			nxtscr = NX_REPAINT;
			break;
		case CAP_SAVE:
			if (selsave("CAP", name)) {
				strcpy(simname, name);
				capsave();
			}
			nxtscr = NX_REPAINT;
			break;
		case CAP_VERIFY:
			nxtscr = SCR_VERIFY;
			break;
		case CAP_DELETE:
			delfile("CAP", name);
			if (prtkind == PK_CAPSULE && stricmp(name, simname))
				edchg = -1;
			nxtscr = NX_REPAINT;
			break;
		case CAP_PRINT:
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
