/*
 * DSGSCR.C - the design screen and the Undo menu item, at 0x08c82..0x0914e
 * (1228 bytes).  Two link a6 frames, no tail gap.  1502 bytes of .data at
 * 0x312f0: the design module's tables, then their literals, then this
 * file's literals "mainscr" through "Undo Insert" at 0x317e4, in source order.
 *
 *   0x08c82  dsgscr   686  the Design Control Module screen (screen 7)
 *   0x08f30  undomnu  542  label menu 3 item 1 from the last edit command
 *
 * DSGSCR is screen 7 in mainmnu.c's dispatcher (0x2c6ba).  If dsgpath names
 * a file that opens, it becomes simname and is loaded; a design that loads
 * sets prtkind 1.  Then the "OSI/CACD SYSTEM 2 / DESIGN CONTROL MODULE /
 * VERSION 24/4279.3" banner, the designer, the security clearance and the
 * cybertank's name (or "<None>"), and the dialog loop on menu 7.  With a
 * loaded design it goes straight on to screen 9.
 *
 * UNDOMNU reads edcmd -- or, when that is Redo and redoflg is set, redocmd,
 * the command being redone -- and sets the item to "Can't Undo" (disabled),
 * "Undo Cut/Paste/Typing/Clear/Select", "Redo" or "Undo Insert".  It is
 * called only from edreset 0x914e and EdSaveUndo 0x918e, just above.
 *
 * DATA.  The tables at 0x312f0..0x31532 are the design screens' shared
 * state: dsgpath (the design to open), parts (the six design
 * choices), undocmd, hexdig and serbuf (the serial number), dsnlast.
 * Their literals, "Tank Class" .. "Accelerator" and the empty "" slots, are
 * pooled at 0x31532, directly ahead of "mainscr": so they are defined at the
 * top of this file, before any function.  btllist.c between btlscr's data
 * and these has no .data, but nothing there uses them; their users are this
 * file, edcmds.c, dsnprnt.c, menucmd.c, chasscr.c, dsnpage.c and dsnpick.c.
 * dsgpath's 80 bytes are all zero, the size to parts.  PART's string
 * members are BYTE * here: c068 does not initialise a LONG from a literal.
 *
 * NAMES.  COINED: dsgscr ("mainscr" is taken by mainscr.c), undomnu.  edopen
 * 0x9522, redoflg 0x3677c and redocmd 0x36780 are edcmds.c's, the module
 * that writes them.  The tables keep their users' names: dsgpath, undocmd
 * (edcmds.c), parts (crdok.c), hexdig, serbuf (dsnprnt.c),
 * dsnlast (dsnpage.c).
 *
 * FLAGS: c068 -s -Z; c168 base plus -M -Q; as68 -j -k -q -r -m -g -c.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "ctrtext.h"
#include "curpane.h"
#include "design.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgpoll.h"
#include "dsgscr.h"
#include "edcmds.h"
#include "fileact.h"
#include "gtclear.h"
#include "mainscr.h"
#include "menu.h"
#include "menucmd.h"
#include "mnubar.h"
#include "mnuitem.h"
#include "mnuitms.h"
#include "omega.h"
#include "osbind.h"
#include "prntat.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "string.h"
#include "tdraw.h"
#include "tload.h"
#include "tosdefs.h"
#include "tsave.h"
#include "user.h"

/*
 * This file's own bss (c068 -G), in the image's order: 0x3677c..0x36782.
 */
BYTE redoflg;			/* 0x3677c */
WORD crdleft;			/* 0x3677e -- chasscr.c's name */
BYTE redocmd;			/* 0x36780 */

/*
 * This file's initialised data, 0x312f0..0x31532, ahead of its literals.
 */
BYTE dsgpath[80] = { 0 };		/* 0x312f0 */
PART parts[6] = {			/* 0x31340 */
	"Tank Class", "Name", 11, 0,
		"None", "Cougar X", "Sherman M7", "Olympia \026\027",
		"Bradley M4", "Mercury", "Centaur", "Challenger",
		"M5 Turtle", "Britannia", "Bentley",
		0, 200, 350, 500, 650, 750, 825, 975, 1100, 1500, 2000,
	"Fuel Cells", "Quantity", 8, 0,
		"None", "100 units", "200 units", "300 units",
		"400 units", "500 units", "600 units", "700 units",
		"", "", "",
		0, 20, 60, 100, 140, 180, 250, 300, 0, 0, 0,
	"Drive System", "Type", 11, 0,
		"None", "Light", "Standard", "Heavy",
		"Turbo", "Dual-Turbo", "Gyro", "Flux",
		"Fission", "Fusion", "Ion",
		0, 150, 275, 400, 525, 700, 900, 1200, 1500, 2000, 2500,
	"Weapon Type", "Type", 9, 0,
		"None", "Piercing", "Explosive", "HEAT",
		"Laser", "Turbo Laser", "Gauss Gun", "Plasma Gun",
		"Nuke", "", "",
		0, 175, 250, 475, 675, 750, 900, 1300, 1800, 0, 0,
	"Scanner", "Range", 11, 0,
		"None", "20 Hm - 30\036", "20 Hm - 45\036", "20 Hm - 60\036",
		"35 Hm - 30\036", "35 Hm - 45\036", "35 Hm - 60\036", "50 Hm - 30\036",
		"50 Hm - 45\036", "50 Hm - 60\036", "50 Hm - 90\036",
		0, 100, 150, 225, 300, 375, 500, 650, 750, 850, 1000,
	"Special Items", "Name", 9, 0,
		"Energy Miser", "Comm-Link", "Repair Kit", "Scanner Lock",
		"Listener", "Jammer", "Launcher", "Shield",
		"Accelerator", "", "",
		250, 325, 375, 450, 500, 750, 800, 1450, 1975, 0, 0
};
BYTE undocmd = 0;			/* 0x31508 -- edcmds.c's */
BYTE hexdig[] = "0123456789ABCDEF";	/* 0x3150a -- dsnprnt.c's */
BYTE serbuf[] = "OSI-*****-*****-***";	/* 0x3151c -- dsnprnt.c's */
WORD dsnlast = 6;			/* 0x31530 -- dsnpage.c's */

WORD dsgscr(n)
WORD n;
{
	WORD	fd;

	if (dsgpath[0]) {
		if ((fd = Fopen(dsgpath, RMODE_RD)) >= 0) {
			Fclose(fd);
			strcpy(simname, dsgpath);
			if (edopen())
				prtkind = PK_DESIGN;
			else
				prtkind = PK_NONE;
		}
	}
	TLoad(DISK_OPS, "mainscr", TG_PANEL);
	do {
		setshow(0);
		Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
		Tdraw(AT(0), AT(0), TG_PANEL, TL_BACKDROP);
		mnubar(4, MNU_DESK, MNU_CYBERTANK, MNU_CAPEDIT, MNU_CAPSULE);
		edreset();
		mnuitms(MB_CYBERTANK, CYB_SAVE, CYB_PRINT, MA_DISABLE);
		mnuitms(MB_CAPEDIT, CED_UNDO, CED_EXPAND, MA_DISABLE);
		mnuitem(MB_CAPSULE, CAP_PRINT, MA_DISABLE);
		mnuitms(MB_CAPSULE, CAP_INCLUDE, CAP_VERIFY, MA_DISABLE);
		ctrtext(AT(24), AT(6), 148, INK_TEXT, "OSI/CACD SYSTEM 2");
		ctrtext(AT(30), AT(6), 148, INK_TEXT, "DESIGN CONTROL MODULE");
		ctrtext(AT(36), AT(6), 148, INK_TEXT, "VERSION 24/4279.3");
		prntat(AT(54), AT(12), INK_TEXT, "Cybertank Designer: %s",
		    usrrec.ur_name);
		prntat(AT(66), AT(12), INK_TEXT, "Security Clearance: %s",
			gtclear());
		prntat(AT(78), AT(12), INK_TEXT, "Cybertank Name    : %s",
			prtkind == PK_DESIGN ? cybdsgn.cybname : "<None>");
		scrflip();
		do {
			dlgnew();
			dlgadd(DI_PROC, dlgnul, DS_EXIT,
			       DI_PROC, tnkinfo, DA_END);
			if (prtkind == PK_DESIGN) {
				nxtscr = SCR_EDITOR;
				dlgdraw(0);
			} else {
				nxtscr = NX_STAY;
				while (!nxtscr) {
					dlgrun(0L, 0L);
					menucmd(SCR_DESIGN);
				}
			}
			dlgend();
		} while (nxtscr < NX_REPAINT);
	} while (nxtscr < 0);
	Tfree(TG_PANEL);
	return (nxtscr);
}

VOID undomnu()
{
	WORD	k;

	if (edcmd == EC_REDO && redoflg)
		k = redocmd;
	else
		k = edcmd;
	switch (k) {
	case EC_NONE:
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_DISABLE);
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_TEXT, "Can't Undo");
		break;
	case EC_CUT:
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_ENABLE);
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_TEXT, "Undo Cut");
		break;
	case EC_PASTE:
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_ENABLE);
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_TEXT, "Undo Paste");
		break;
	case EC_TYPING:
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_ENABLE);
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_TEXT, "Undo Typing");
		break;
	case EC_CLEAR:
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_ENABLE);
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_TEXT, "Undo Clear");
		break;
	case EC_SELECT:
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_ENABLE);
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_TEXT, "Undo Select");
		break;
	case EC_REDO:
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_ENABLE);
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_TEXT, "Redo");
		break;
	case EC_INSERT:
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_ENABLE);
		mnuitem(MB_CAPEDIT, CED_UNDO, MA_TEXT, "Undo Insert");
		break;
	}
}
