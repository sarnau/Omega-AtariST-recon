/*
 * POSSET.C - the start-position screen, whole, at 0x17b0c..0x18392.
 *
 * Seven link a6 frames and no tail gap, 2182 bytes, and 214 bytes of
 * .data at 0x32c1c:
 *
 *   0x17b0c  posset   870  the screen: load, place, run the dialog
 *   0x17e72  poskey    76  keys - _ = + switch the team being placed
 *   0x17ebe  posgrid  230  add the 3x3 compass buttons as items 3..10
 *   0x17fa4  posclik  422  a compass button: move that team's start square
 *   0x1814a  setteam  208  the two team radio buttons
 *   0x1821a  teamtxt  158  the team panel
 *   0x182b8  posmenu  218  the menu handler
 *
 * Here each team's starting square on the battlefield is chosen.  posset
 * loads the DEBUG, TERRAIN and POSIT tile groups and fldname plus ".FLD",
 * places a start square for any team without one, and refuses a field it
 * cannot load or place with "Invalid Battlefield".  Otherwise it builds the
 * dialog and runs dialog and menu until the menu names a next screen.
 * A compass click moves the current team's start square one step, refusing
 * -- with a beep -- the other team's square and twenty terrain codes, the
 * same twenty committed fldok.c refuses.
 *
 * ONE FILE, AND THE DATA PROVES IT.  Three agents built this range as three
 * pieces, and two of them had been registered as posset.c and posit.c.
 * Concatenated they are byte-identical under one flag set, which alone
 * would be weak evidence.  What settles it is .data: with the seven lookup
 * tables defined at the top of this one file, the object's 214 bytes lay
 * out as tables, then posset's strings, then posit's -- and that matches
 * the image at 0x32c1c byte for byte.  As separate files posset's strings
 * would have preceded the tables.
 *
 * The screen is also where the tile library stops: it is reached only from
 * the dispatcher at 0x2c71e, and every function here is referenced only
 * from inside it, whereas committed tmouse.c below is library code called
 * from all over.
 *
 * NAMES.  All seven functions are COINED -- posset on simset's model, the
 * rest from what they do -- and so are the tables (gridval, gridflg, gridx,
 * gridy, posdx, posdy, nopos).  posteam 0x36ee8 was first spelled curteam,
 * which is already committed at 0x36fb4 as a WORD; the tree-wide name
 * check caught the clash.  Tsetmap 0x15fe6 is credits.c's, and an empty
 * stub in this image.  selsave 0x154ae and fldpath 0x1566a are COINED.
 *
 * BYTE-IDENTICAL: 2182 bytes of text with 0 masked and 0 strong
 * mismatches, and 214 bytes of data identical to the image.
 *
 * FLAGS: the base plus c168 -W -P and -@idxreg -@relcidx -@right -@idxstore
 * -@usizeof -@idx2d (most of them fldok.c's, for the same refusal loop), and
 * the new -@cvtcc and -@scrword; c068 -c -S -j; as68 -x.
 * NEW FLAG -@cvtcc: `row = currow + posdy[dir]' loads both bytes, then
 * widens both -- -@cvtchar extended to a byte on the left of the add.
 * NEW FLAG -@scrword: -P is needed for `12 - posteam' but also sends
 * fldmap[row][col]'s pointer add through d3, which the original does not
 * do; this keeps -P's word-to-long form off that one a[i][j] add.  Both
 * forced onto every committed module: 0 objects change.
 */
#include "portab.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "ctrtext.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgpoll.h"
#include "dlgtone.h"
#include "dokey.h"
#include "drwfld.h"
#include "drwshow.h"
#include "drwstrt.h"
#include "fileact.h"
#include "fileio.h"
#include "filesel.h"
#include "fillrec.h"
#include "fldrnd.h"
#include "keyget.h"
#include "ldfld.h"
#include "mapset.h"
#include "menu.h"
#include "mnubar.h"
#include "mnuitem.h"
#include "mnusel.h"
#include "msgwait.h"
#include "omega.h"
#include "optset.h"
#include "posset.h"
#include "savechg.h"
#include "savesim.h"
#include "scrdiss.h"
#include "tdraw.h"
#include "tedctl.h"
#include "terscr.h"
#include "tlib.h"
#include "tload.h"
#include "tsave.h"

WORD gridval[] = {
	K_UP, K_KP9, K_RIGHT, K_KP3, K_DOWN, K_KP1, K_LEFT, K_KP7, K_KP5
};
WORD gridflg[] = {
	IMG_UP, PT_NE, IMG_RIGHT, PT_SE, IMG_DOWN, PT_SW, IMG_LEFT, PT_NW,
	PT_CENTRE
};
WORD gridx[] = {117, 126, 126, 126, 117, 108, 108, 108, 117};
WORD gridy[] = {36, 36, 42, 49, 49, 49, 42, 36, 42};
BYTE posdx[] = {0, 1, 1, 1, 0, -1, -1, -1};
BYTE posdy[] = {-1, -1, 0, 1, 1, 1, 0, -1};
BYTE nopos[] = {'=', '>', '?', '@', 'A', 'B', 'C', 'D', 'H', 'I', 'J', 'K', 'R', 'S', 'U', 'V', 'W', 'X', '\\', '^'};

/*
 * This file's own bss (c068 -G), in the image's order: 0x36ee8..0x36eea.
 */
BYTE posteam;			/* 0x36ee8 */

WORD posset(n)
WORD n;
{
	BYTE	fname[80];
	BYTE	first;

	first = (BYTE) -1;
	TLoad(DISK_OPS, "DEBUG", TG_SCREEN);
	Tsetmap(tmapb);
	TLoad(DISK_OPS, "TERRAIN", TG_TERRAIN);
	Tsetmap(tmapa);
	TLoad(DISK_OPS, "POSIT", TG_PANEL);
	optword = 0;
	optset(OPT_B5, (BYTE) -1);
	fldpath(simcpu.fldname, fname);
	addext(fname, "FLD", (BYTE) -1);
	if (!ldfld(2, fname) || (!simcpu.strty[0] && !fldrnd(-1))
	    || (!simcpu.strty[1] && !fldrnd(-2))) {
		beep();
		msgwait("Invalid Battlefield", 0L, 0L, "Any stroke to exit.");
		nxtscr = SCR_SIMSET;
	} else {
		while ((BYTE) -1 != 0) {
			setshow(0);
			Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
			Tdraw(AT(0), AT(0), TG_SCREEN, TL_BACKDROP);
			Tdraw(AT(0), AT(0), TG_PANEL, PT_PANEL);
			mnubar(2, MNU_DESK, MNU_SETUP);
			mnuitem(MB_SETUP, STP_POSITION, MA_DISABLE);
			mnuitem(MB_SETUP, STP_LOAD, MA_DISABLE);
			dlgnew();
			dlgadd(DI_PROC, dlgnul, DS_EXIT,
			       DI_PROC, tnkinfo, DA_END);
			dlgadd(DI_KEY, poskey, DA_END);
			posgrid(0, posclik);
			dlgadd(DI_BUTTON, AT(68), AT(92), "Team 1",
			       DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
			       DA_KEY, '1', DA_CALL, setteam,
			       DI_BUTTON, AT(81), AT(92), "Team 2",
			       DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
			       DA_KEY, '2', DA_CALL, setteam, DA_END);
			if (first) {
				posteam = 0;
				currow = simcpu.strty[posteam];
				curcol = simcpu.strtx[posteam];
				mapset(curcol - 1, currow - 1);
				first = 0;
			}
			DLItem(PS_TEAM + posteam, DS_DISABLED);
			teamtxt();
			drwfld(0, (BYTE) -1);
			drwstrt();
			nxtscr = NX_STAY;
			do {
				dlgrun(0L, 0L);
				posmenu();
			} while (!nxtscr);
			dlgend();
			if (nxtscr != SCR_POSITION) {
				break;
			}
		}
	}
	Tfree(TG_TERRAIN);
	Tfree(TG_SCREEN);
	Tfree(TG_PANEL);
	return (nxtscr);
}

WORD poskey(item, key)
WORD	item;
WORD	key;
{
	if (key == '-' || key == '_' || key == '=' || key == '+') {
		setteam(PS_TEAM + 1 - posteam);
		return ((BYTE) -1);
	}
	return (0);
}

VOID posgrid(all, proc)
BYTE	all;
LONG	proc;
{
	WORD	i;

	for (i = 1; i <= (all ? 9 : 8); i++)
		dlgadd(DI_BUTTON, AT(gridy[i - 1]), AT(gridx[i - 1]), 0L,
		       DA_IMG, gridflg[i - 1]
		       + ((i / 2 == (i + 1) / 2 || i == 9)
			  ? IMG(POSIT_SET, 0) : 0),
		       DA_COLOR, INK_LABEL, DA_KEY, gridval[i - 1],
		       DA_CALL, proc, DS_ON, DA_END);
}

VOID posclik(item)
WORD	item;
{
	WORD	dir;
	WORD	i;
	WORD	row;
	WORD	col;
	BYTE	ok;

	dir = item - PS_GRID;
	ok = -1;
	if (item < PS_GRID || item > PS_GRIDLAST)
		return;
	row = currow + posdy[dir];
	col = curcol + posdx[dir];
	if (row == simcpu.strty[1 - posteam] && col == simcpu.strtx[1 - posteam])
		ok = 0;
	else
		for (i = 0; i < sizeof(nopos) && ok; i++)
			if (fldmap[row][col] == nopos[i])
				ok = 0;
	if (!ok) {
		beep();
		return;
	}
	if (posdy[dir])
		ctlbump(TE_MAPY, posdy[dir]);
	if (posdx[dir])
		ctlbump(TE_MAPX, posdx[dir]);
	drwshow();
	simcpu.strty[posteam] = currow;
	simcpu.strtx[posteam] = curcol;
	drwstrt();
	teamtxt();
}

VOID setteam(item)
WORD item;
{
	WORD	team;

	if ((team = item - PS_TEAM) != posteam) {
		DLItem(PS_TEAM + posteam, DC_DISABLED);
		posteam = team;
		DLItem(PS_TEAM + posteam, DS_DISABLED);
		teamtxt();
		currow = simcpu.strty[posteam];
		curcol = simcpu.strtx[posteam];
		drwfld(0, (BYTE) -1);
		drwstrt();
		mapset(curcol - 1, currow - 1);
	}
	return;
}

VOID teamtxt()
{
	fillrec(AT(13), AT(88), AT(29), AT(154), CLR_WHITE);
	ctrtext(AT(16), AT(88), 66, INK_TEXT, "Team %d", posteam + 1);
	ctrtext(AT(23), AT(88), 66, INK_TEXT, "X,Y: %2d, %2d",
	    simcpu.strtx[posteam], simcpu.strty[posteam]);
}

VOID posmenu()
{
	WORD	sel;
	WORD	item;

	sel = mnusel();
	item = sel & 0xff;
	switch (sel >> 8) {
	case MB_DESK:
		dokey(item);
		break;
	case MB_SETUP:
		switch (item) {
		case STP_TANK:
			nxtscr = SCR_SIMSET;
			break;
		case STP_TEAMS:
			nxtscr = SCR_TEAMS;
			break;
		case STP_SAVE:
			if (selsave("SIM", simname) && savesim())
				nxtscr = SCR_MAIN;
			else
				nxtscr = NX_REPAINT;
			break;
		case STP_EXIT:
			nxtscr = SCR_MAIN;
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
