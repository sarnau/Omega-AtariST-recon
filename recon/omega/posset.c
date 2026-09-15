/*
 * POSSET.C - the start-position screen, at 0x17b0c..0x17e72.
 *
 * One link a6 frame, 870 bytes: posset, the screen where each team's
 * starting square on the battlefield is set.  Its only caller is the
 * screen dispatcher at 0x2c71e; its item procedures and menu handler are
 * committed posit.c (setteam, teamtxt, posmenu) and the three functions at
 * 0x17e72..0x1814a.
 *
 * It loads the DEBUG, TERRAIN and POSIT tile groups, loads fldname plus
 * ".FLD" and places a start square for any team that has none.  A field it
 * cannot load or place is refused with "Invalid Battlefield" and sends the
 * player back to setup.  Otherwise it builds the dialog -- the standard
 * 8/dlgnul/tnkinfo opening, a key handler, the map items and the two team
 * buttons -- puts the cursor on team 1's start square the first time
 * round, and runs dialog and menu until the menu names a next screen.
 *
 * WHERE THE TILE LIBRARY STOPS.  Directly below is committed tmouse.c.
 * There is no flag conflict between them, so the flags do not prove a
 * boundary -- but everything else does: this is a screen reached only from
 * the dispatcher, its callees are referenced only from inside it, and
 * Tmouse and TPallette are library routines called from all over.
 *
 * NAMES.  posset is COINED on simset's model.  Tsetmap 0x15fe6 is committed
 * credits.c's -- and in this image it is an empty link/unlk/rts stub.
 * fldpath 0x1566a, tmapa 0x357f2 and tmapb 0x35802 are COINED.
 * poskey 0x17e72, posgrid 0x17ebe and posclik 0x17fa4 are PLACEHOLDERS for
 * the three callbacks whose own file is not reconstructed yet; they follow
 * whatever that file calls them.  setteam, teamtxt, posmenu and posteam are
 * committed posit.c's.
 *
 * SOURCE FORMS PINNED BY A BYTE.  `while ((BYTE) -1 != 0)' is the only form
 * that gives move.b #-1 / bne with no ext.w.  `if (nxtscr != 5) { break; }'
 * gives beq over bra.  fname[80] is declared before first.
 *
 * BYTE-IDENTICAL: 870 bytes, 0 masked and 0 strong mismatches.  The masked
 * skeleton occurs once in the text.
 *
 * FLAGS: the base plus c168 -W (the ext.w on (BYTE) -1 arguments) and -P --
 * the same -P posit.c needs for the same `11 + posteam', which is mild
 * evidence the two are one file -- and c068 -c for the one-byte local.
 */
#include "portab.h"

EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID Tsetmap();			/* 0x15fe6 -- empty stub, credits.c's name */
EXTERN VOID fldpath();			/* 0x1566a -- dirpath(&dirlist, name, dest) */
EXTERN VOID optset();			/* 0x202f4 */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN BYTE ldfld();			/* 0x21d66 */
EXTERN BYTE fldrnd();			/* 0x21540 */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN VOID msgwait();			/* 0x23b68 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID mnubar();			/* 0x237a8 */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN VOID dlgrun();			/* 0xd530 */
EXTERN VOID dlgend();			/* 0xd86a */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID mapset();			/* 0x21d16 */
EXTERN VOID drwfld();			/* 0x2059e */
EXTERN VOID drwstrt();			/* 0x2220a */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID poskey();			/* 0x17e72 -- dlgadd type 7 key handler */
EXTERN VOID posgrid();			/* 0x17ebe */
EXTERN VOID posclik();			/* 0x17fa4 -- passed to posgrid */
EXTERN VOID setteam();			/* 0x1814a -- the Team 1 / Team 2 buttons */
EXTERN VOID teamtxt();			/* 0x1821a */
EXTERN VOID posmenu();			/* 0x182b8 -- sets nxtscr */

EXTERN BYTE tmapa[];			/* 0x357f2 */
EXTERN BYTE tmapb[];			/* 0x35802 */
EXTERN BYTE posteam;			/* 0x36ee8 */
EXTERN BYTE fldname[];			/* 0x3902a */
EXTERN BYTE strty[];			/* 0x39033 */
EXTERN BYTE strtx[];			/* 0x39035 */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE currow;			/* 0x390e2 */
EXTERN BYTE curcol;			/* 0x39142 */
EXTERN WORD optword;			/* 0x39278 */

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
			mnuitem(2, 3, 16);
			mnuitem(2, 4, 16);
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
