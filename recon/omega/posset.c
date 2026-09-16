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
#include "menu.h"
WORD poskey();
VOID posgrid();
VOID posclik();
VOID setteam();
VOID teamtxt();
VOID posmenu();
WORD gridval[] = {264, 257, 258, 259, 260, 261, 262, 263, 256};
WORD gridflg[] = {26, 2, 30, 6, 28, 8, 32, 4, 10};
WORD gridx[] = {117, 126, 126, 126, 117, 108, 108, 108, 117};
WORD gridy[] = {36, 36, 42, 49, 49, 49, 42, 36, 42};
BYTE posdx[] = {0, 1, 1, 1, 0, -1, -1, -1};
BYTE posdy[] = {-1, -1, 0, 1, 1, 1, 0, -1};
BYTE nopos[] = {'=', '>', '?', '@', 'A', 'B', 'C', 'D', 'H', 'I', 'J', 'K', 'R', 'S', 'U', 'V', 'W', 'X', '\\', '^'};



EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID Tsetmap();			/* 0x15fe6 */
EXTERN VOID fldpath();			/* 0x1566a */
EXTERN VOID optset();			/* 0x202f4 */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN BYTE ldfld();			/* 0x21d66 */
EXTERN BYTE fldrnd();			/* 0x21540 */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN VOID msgwait();			/* 0x23b68 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID mnubar();			/* 0x237a8 */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN VOID dlgnew();			/* 0x0d1c2 */
EXTERN VOID dlgadd();			/* 0x0d1ea */
EXTERN VOID dlgrun();			/* 0x0d530 */
EXTERN VOID dlgend();			/* 0x0d86a */
EXTERN VOID DLItem();			/* 0x0d890 */
EXTERN VOID mapset();			/* 0x21d16 */
EXTERN VOID drwfld();			/* 0x2059e */
EXTERN VOID drwstrt();			/* 0x2220a */
EXTERN VOID dlgnul();			/* 0x22860 -- dlgnul.c */
EXTERN VOID tnkinfo();			/* 0x1d93a */

EXTERN BYTE tmapa[];			/* 0x357f2 */
EXTERN BYTE tmapb[];			/* 0x35802 */
EXTERN BYTE fldname[];			/* 0x3902a */
EXTERN BYTE strty[];			/* 0x39033 */
EXTERN BYTE strtx[];			/* 0x39035 */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE currow;			/* 0x390e2 */
EXTERN BYTE curcol;			/* 0x39142 */
EXTERN WORD optword;			/* 0x39278 */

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
	TLoad(1, "DEBUG", 1);
	Tsetmap(tmapb);
	TLoad(1, "TERRAIN", 3);
	Tsetmap(tmapa);
	TLoad(1, "POSIT", 2);
	optword = 0;
	optset(32, (BYTE) -1);
	fldpath(fldname, fname);
	addext(fname, "FLD", (BYTE) -1);
	if (!ldfld(2, fname) || (!strty[0] && !fldrnd(-1))
	    || (!strty[1] && !fldrnd(-2))) {
		beep();
		msgwait("Invalid Battlefield", 0L, 0L, "Any stroke to exit.");
		nxtscr = 4;
	} else {
		while ((BYTE) -1 != 0) {
			setshow(0);
			Tdraw(8000, 8000, 0, 41);
			Tdraw(8000, 8000, 1, 0);
			Tdraw(8000, 8000, 2, 1);
			mnubar(2, 0, 5);
			mnuitem(2, 3, MA_DISABLE);
			mnuitem(2, 4, MA_DISABLE);
			dlgnew();
			dlgadd(8, dlgnul, 20, 8, tnkinfo, 0);
			dlgadd(7, poskey, 0);
			posgrid(0, posclik);
			dlgadd(1, 8068, 8092, "Team 1", 38, 209, 42, 210, 32, 49, 34, setteam,
			       1, 8081, 8092, "Team 2", 38, 209, 42, 210, 32, 50, 34, setteam,
			       0);
			if (first) {
				posteam = 0;
				currow = strty[posteam];
				curcol = strtx[posteam];
				mapset(curcol - 1, currow - 1);
				first = 0;
			}
			DLItem(11 + posteam, 16);
			teamtxt();
			drwfld(0, (BYTE) -1);
			drwstrt();
			nxtscr = 0;
			do {
				dlgrun(0L, 0L);
				posmenu();
			} while (!nxtscr);
			dlgend();
			if (nxtscr != 5) {
				break;
			}
		}
	}
	Tfree(3);
	Tfree(1);
	Tfree(2);
	return (nxtscr);
}



EXTERN VOID dlgadd();			/* 0x0d1ea */
EXTERN VOID ctlbump();			/* 0x010d0 */
EXTERN VOID drwshow();			/* 0x2044a */
EXTERN VOID drwstrt();			/* 0x2220a */
EXTERN VOID beep();			/* 0x2cfac */

EXTERN BYTE posteam;			/* 0x36ee8 */
EXTERN BYTE strty[];			/* 0x39033 */
EXTERN BYTE strtx[];			/* 0x39035 */
EXTERN BYTE currow;			/* 0x390e2 */
EXTERN BYTE curcol;			/* 0x39142 */
EXTERN BYTE fldmap[][64];			/* 0x39f0e */

WORD poskey(item, key)
WORD	item;
WORD	key;
{
	if (key == '-' || key == '_' || key == '=' || key == '+') {
		setteam(12 - posteam);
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
		dlgadd(1, 8000 + gridy[i - 1], 8000 + gridx[i - 1], 0L,
		       37, gridflg[i - 1] + ((i / 2 == (i + 1) / 2 || i == 9) ? 256 : 0),
		       38, 209, 32, gridval[i - 1], 34, proc, 18, 0);
}

VOID posclik(item)
WORD	item;
{
	WORD	dir;
	WORD	i;
	WORD	row;
	WORD	col;
	BYTE	ok;

	dir = item - 3;
	ok = -1;
	if (item < 3 || item > 10)
		return;
	row = currow + posdy[dir];
	col = curcol + posdx[dir];
	if (row == strty[1 - posteam] && col == strtx[1 - posteam])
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
		ctlbump(3, posdy[dir]);
	if (posdx[dir])
		ctlbump(2, posdx[dir]);
	drwshow();
	strty[posteam] = currow;
	strtx[posteam] = curcol;
	drwstrt();
	teamtxt();
}




EXTERN VOID DLItem();			/* 0x0d890 */
EXTERN BOOLEAN selsave();			/* 0x154ae */
EXTERN VOID drwfld();			/* 0x2059e */
EXTERN VOID mapset();			/* 0x21d16 */
EXTERN VOID drwstrt();			/* 0x2220a */
EXTERN WORD mnusel();			/* 0x2293a */
EXTERN VOID dokey();			/* 0x23832 */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN BOOLEAN savesim();			/* 0x2c9f0 */

EXTERN BYTE posteam;			/* 0x36ee8 */
EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE strty[];			/* 0x39033 */
EXTERN BYTE strtx[];			/* 0x39035 */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE currow;			/* 0x390e2 */
EXTERN BYTE curcol;			/* 0x39142 */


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
