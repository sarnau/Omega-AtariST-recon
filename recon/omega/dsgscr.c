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
 * state: dsgpath (the design to open), parts and spitem (the six chassis
 * descriptors), undocmd, hexdig and serbuf (the serial number), dsnlast.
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
 * (edcmds.c), parts, spitem (crdok.c, chasscr.c), hexdig, serbuf (dsnprnt.c),
 * dsnlast (dsnpage.c).
 *
 * FLAGS: c068 -s -Z; c168 base plus -M -Q; as68 -j -k -q -r -m -g -c.
 */
#include "portab.h"
#include "menu.h"
#include "osbind.h"
#include "string.h"
#include "tosdefs.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

typedef struct {
	BYTE	*pt_title;			/* 0  "Tank Class", "Special Items" */
	BYTE	*pt_abbr;			/* 4  the one-line caption */
	BYTE	pt_cnt;				/* 8  live entries in pt_name and pt_cost */
	BYTE	pt_pad9;
	BYTE	*pt_name[11];		/* 10 "None", "Cougar X", ... */
	WORD	pt_cost[11];		/* 54 what each one costs in credits */
} PART;

EXTERN VOID edreset();			/* 0x914e */
EXTERN WORD edopen();			/* 0x9522 */
EXTERN VOID menucmd();			/* 0x9ad0 */
EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN VOID dlgdraw();			/* 0xd4b4 */
EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN VOID dlgend();			/* 0xd86a */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN VOID mnuitms();			/* 0x22778 */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID mnubar();			/* 0x237a8 */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN BYTE *gtclear();			/* 0x2cad0 */

EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE cybname[];			/* 0x38f66 */
EXTERN BYTE edcmd;			/* 0x38f8c */
EXTERN WORD prtkind;			/* 0x38f8e */
EXTERN WORD nxtscr;			/* 0x390bc */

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
PART parts[5] = {			/* 0x31340 */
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
		0, 100, 150, 225, 300, 375, 500, 650, 750, 850, 1000
};
PART spitem = {				/* 0x314bc */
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
				prtkind = 1;
			else
				prtkind = 0;
		}
	}
	TLoad(1, "mainscr", 2);
	do {
		setshow(0);
		Tdraw(8000, 8000, 0, 41);
		Tdraw(8000, 8000, 2, 0);
		mnubar(4, 0, 6, 7, 8);
		edreset();
		mnuitms(2, 3, 8, MA_DISABLE);
		mnuitms(3, 1, 10, MA_DISABLE);
		mnuitem(4, 7, MA_DISABLE);
		mnuitms(4, 3, 5, MA_DISABLE);
		ctrtext(8024, 8006, 148, 16, "OSI/CACD SYSTEM 2");
		ctrtext(8030, 8006, 148, 16, "DESIGN CONTROL MODULE");
		ctrtext(8036, 8006, 148, 16, "VERSION 24/4279.3");
		prntat(8054, 8012, 16, "Cybertank Designer: %s", usrrec.ur_name);
		prntat(8066, 8012, 16, "Security Clearance: %s", gtclear());
		prntat(8078, 8012, 16, "Cybertank Name    : %s",
			prtkind == 1 ? cybname : "<None>");
		scrflip();
		do {
			dlgnew();
			dlgadd(8, dlgnul, 20, 8, tnkinfo, 0);
			if (prtkind == 1) {
				nxtscr = 9;
				dlgdraw(0);
			} else {
				nxtscr = 0;
				while (!nxtscr) {
					dlgrun(0L, 0L);
					menucmd(7);
				}
			}
			dlgend();
		} while (nxtscr < -1);
	} while (nxtscr < 0);
	Tfree(2);
	return (nxtscr);
}

VOID undomnu()
{
	WORD	k;

	if (edcmd == 7 && redoflg)
		k = redocmd;
	else
		k = edcmd;
	switch (k) {
	case 0:
		mnuitem(3, 1, MA_DISABLE);
		mnuitem(3, 1, MA_TEXT, "Can't Undo");
		break;
	case 2:
		mnuitem(3, 1, MA_ENABLE);
		mnuitem(3, 1, MA_TEXT, "Undo Cut");
		break;
	case 3:
		mnuitem(3, 1, MA_ENABLE);
		mnuitem(3, 1, MA_TEXT, "Undo Paste");
		break;
	case 4:
		mnuitem(3, 1, MA_ENABLE);
		mnuitem(3, 1, MA_TEXT, "Undo Typing");
		break;
	case 5:
		mnuitem(3, 1, MA_ENABLE);
		mnuitem(3, 1, MA_TEXT, "Undo Clear");
		break;
	case 6:
		mnuitem(3, 1, MA_ENABLE);
		mnuitem(3, 1, MA_TEXT, "Undo Select");
		break;
	case 7:
		mnuitem(3, 1, MA_ENABLE);
		mnuitem(3, 1, MA_TEXT, "Redo");
		break;
	case 9:
		mnuitem(3, 1, MA_ENABLE);
		mnuitem(3, 1, MA_TEXT, "Undo Insert");
		break;
	}
}
