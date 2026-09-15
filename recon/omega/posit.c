/*
 * POSIT.C - the item procedures and menu handler of the start-position
 * screen, at 0x1814a..0x18392.
 *
 * Three link a6 frames and no tail gap, 584 bytes: setteam 0x1814a (208),
 * teamtxt 0x1821a (158) and posmenu 0x182b8 (218).  The screen itself is
 * the dialog at 0x17b0c, which edits where each team starts on the
 * battlefield; its literals here are "POSIT", "FLD", "Team 1", "Team 2",
 * "Team %d" and "X,Y: %2d, %2d", and POSIT.TLB is on the game disk.  All
 * three are referenced only from inside 0x17b0c..0x18392, which is what a
 * dialog's callbacks look like.
 *
 * setteam is the procedure behind the two team radio buttons, items 11 and
 * 12, and 0x17ea8 also calls it as setteam(12 - posteam) to toggle.  On a
 * change it flips the two buttons' DLItem flags, redraws the panel, moves
 * the cursor square onto that team's start square, redraws the field and
 * the start markers and recentres the map.  teamtxt is its private panel
 * painter.  posmenu is the screen's menu handler, the shape of mainmnu.c:
 * menu 1 goes to dokey; in menu 2, Save writes the simulation and leaves
 * for the main screen only if both the selector and the write succeed.
 *
 * NAMES.  setteam, teamtxt and posmenu are COINED from what they do.
 * selsave 0x154ae is COINED by analogy with committed selopen 0x15428, and
 * is provisional.  posteam 0x36ee8 is COINED -- and the agent's first
 * spelling had to be changed: it called this variable curteam, but
 * curteam is already committed at 0x36fb4, a WORD, in teamsel.c, selupd.c
 * and tnkbutn.c.  Two globals of one name at two addresses would clash at
 * link time.  The single-directory name check an agent runs cannot see
 * other files; the tree-wide one caught it.
 *
 * BOUNDARY.  Committed operand.c begins at 0x18392, a different subsystem.
 * The two concatenate byte-identically under a union flag set, but that is
 * weak evidence, and the call graph keeps these three inside the dialog
 * cluster, so the file ends at 0x18392.
 *
 * SOURCE FORMS PINNED BY A BYTE.  The trailing `return;' in setteam and
 * posmenu is the nop before unlk.  Both `default: break;' arms are needed.
 * `if ((team = item - 11) != posteam)' keeps the store inside the test.
 *
 * BYTE-IDENTICAL: 584 bytes, 0 masked and 0 strong mismatches.  Each
 * function's masked skeleton, and the module's, occurs once in the text.
 *
 * FLAGS: the base plus c168 -W (the ext.w on (BYTE) -1, as simset.c and
 * mainmnu.c) and -P (11 + posteam as move #11 / move.b / add -- the only
 * flag in a full sweep that fixes it), c068 -j and as68 -x for the two
 * switches' default arms.
 */
#include "portab.h"

EXTERN VOID DLItem();			/* 0xd890 */
EXTERN BOOLEAN selsave();		/* 0x154ae */
EXTERN VOID drwfld();			/* 0x2059e */
EXTERN VOID mapset();			/* 0x21d16 */
EXTERN VOID drwstrt();			/* 0x2220a */
EXTERN WORD mnusel();			/* 0x2293a */
EXTERN VOID dokey();			/* 0x23832 */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN BOOLEAN savesim();		/* 0x2c9f0 */

EXTERN BYTE posteam;			/* 0x36ee8 */
EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE strty[];			/* 0x39033 */
EXTERN BYTE strtx[];			/* 0x39035 */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE currow;			/* 0x390e2 */
EXTERN BYTE curcol;			/* 0x39142 */

VOID teamtxt();

VOID setteam(item)
WORD item;
{
	WORD	team;

	if ((team = item - 11) != posteam) {
		DLItem(11 + posteam, 24);
		posteam = team;
		DLItem(11 + posteam, 16);
		teamtxt();
		currow = strty[posteam];
		curcol = strtx[posteam];
		drwfld(0, (BYTE) -1);
		drwstrt();
		mapset(curcol - 1, currow - 1);
	}
	return;
}

VOID teamtxt()
{
	fillrec(8013, 8088, 8029, 8154, 1);
	ctrtext(8016, 8088, 66, 16, "Team %d", posteam + 1);
	ctrtext(8023, 8088, 66, 16, "X,Y: %2d, %2d", strtx[posteam], strty[posteam]);
}

VOID posmenu()
{
	WORD	sel;
	WORD	item;

	sel = mnusel();
	item = sel & 0xff;
	switch (sel >> 8) {
	case 1:
		dokey(item);
		break;
	case 2:
		switch (item) {
		case 1:
			nxtscr = 4;
			break;
		case 2:
			nxtscr = 6;
			break;
		case 5:
			if (selsave("SIM", simname) && savesim())
				nxtscr = 2;
			else
				nxtscr = -1;
			break;
		case 6:
			nxtscr = 2;
			break;
		default:
			break;
		}
		break;
	default:
		break;
	}
	return;
}
