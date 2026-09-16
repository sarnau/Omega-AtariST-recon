/*
 * TEFILE.C - the terrain editor's Battlefield and Block menus, at
 * 0x0178e..0x01df2 (1636 bytes, thirteen link a6 frames, no tail gap), and
 * its 118 bytes of literals at 0x30d0c..0x30d82 ("FLD", "Invalid
 * Battlefield!" .. "BLK").
 *
 *   0x178e  tefload  152  Battlefield > Load: offer to save a dirty map,
 *                         pick a .FLD, read it (rdfld), clear the tank bits
 *   0x1826  tefsave  242  Battlefield > Save: refuse unless thirty squares
 *                         can take a tank; pick a name, write it (tewrfld)
 *   0x1918  tefdel    32  Battlefield > Delete
 *   0x1938  tefprt   190  Battlefield > Print: the 64x64 map, one line a row
 *   0x19f6  tesatvw   58  Battlefield > Satellite View: the whole map until
 *                         a key, then the viewport again
 *   0x1a30  tefillm  230  Battlefield > Fill Map (arg 0, undo op 2) and the
 *                         body of Clear Map (arg -1, undo op 3): the
 *                         interior 62x62 set to tetile
 *   0x1b16  tefills  224  Battlefield > Fill Screen (undo op 4): the nine by
 *                         nine viewport, interior squares only
 *   0x1bf6  teclrm    46  Battlefield > Clear Map: tefillm(-1) with tile 0
 *   0x1c24  tebload  124  Block > Load (.BLK, terdblk)
 *   0x1ca0  tebsave   80  Block > Save (tewrblk)
 *   0x1cf0  tebdel    32  Block > Delete
 *   0x1d10  tebclr   170  Block > Clear Block (undo op 9): the current
 *                         25-byte block set to -1
 *   0x1dba  tecpclr   56  Block > Clear Copy: in teplop mode 0, clear bit 7
 *                         of every square and redraw
 *
 * The menu items are temenu's (temode.c, 0x21ac): menu 2 items 1-4, 6, 8-10
 * and menu 3 items 1-3, 5, 6, against the strings "Load", "Save", "Delete",
 * "Print", "Satellite View", "Fill Map", "Fill Screen", "Clear Map" and
 * "Load", "Save", "Delete", "Clear Block", "Clear Copy" at 0x34230.  The
 * undo op numbers are terundo.c's list.  tesave 0x1680 calls tefsave and
 * uses its result.  Every function here is reached only from temenu, and
 * tefillm also from teclrm.
 *
 * NAMES.  COINED here, replacing temode.c's PROVISIONAL m2i1..m3i6:
 * tefload, tefsave, tefdel, tefprt, tesatvw, tefillm, tefills, teclrm,
 * tebload, tebsave, tebdel, tebclr, tecpclr.  COINED for externs:
 * terdblk 0x16f2 / tewrfld 0x1726 / tewrblk 0x175a (the fileact callbacks:
 * Fread/Fwrite of blkbuf's 1000 bytes and fldmap's 4096), teblk 0x364b0
 * (the current block, drwfld.c's "byte at 0x364b0"), teprchr 0x30c1c (the
 * print character for each terrain code, in the editor's table block).
 * Everything else is its committed declarer's.
 *
 * FLAGS: c068 -s -c; c168 base plus -W -1 -@bconst -@idx2d -@idxthru
 * -@idxadd -@addchar -@asgbyte -@reldefer -@relkl -@addzvh; as68 base.
 *   -c         tefillm/tefills/teclrm/tebclr's BYTE locals one to a byte
 *   -W         the (BYTE) -1 arguments keep their ext.w
 *   -1 -@bconst  `currow = curcol = 1' loads move.b #1 (ldfld.c's pair)
 *   -@idx2d    fldmap[y][x]
 *   -@idxthru -@idxadd -@addchar -@asgbyte  tefprt's
 *              row[x] = teprchr[fldmap[y][x]]: the table indexed by a
 *              widened byte through a0, the store through (a0,d1.w)
 *   -@reldefer tefills' `y < top + 9': the char left widens after the right
 *   -@relkl    NEW: tebclr's `0 == teplop' -- move.b / ext.w / cmp.w #0 /
 *              seq, the image's only one; `teplop == 0' is move.b / seq
 *   -@addzvh   NEW: tebclr's block address, 0L + (0L + (n * 25L + blkbuf)),
 *              adds up in d1 and d0 where the stock rows spill twice
 */
#include "portab.h"

/*
 * One cell of a 5x5 terrain block, given the block's first byte -- temode.c's
 * macro, verbatim.  BLOCK is the first byte of block n.
 */
#define BLKCELL(base, r, c)	(*((LONG) (c) + ((LONG) (r) * 5 + (base))))
#define BLOCK(n)		((LONG) (n) * 25 + blkbuf)

EXTERN WORD tesave();			/* 0x01680 -- PROVISIONAL (temode.c), offer to save map (0) or blocks (1) */
EXTERN BOOLEAN terdblk();		/* 0x016f2 -- COINED, read the 1000 block bytes */
EXTERN BOOLEAN tewrfld();		/* 0x01726 -- COINED, write the 4096-byte map */
EXTERN BOOLEAN tewrblk();		/* 0x0175a -- COINED, write the 1000 block bytes */
EXTERN VOID tepalet();			/* 0x02c32 -- PROVISIONAL (terscr.c) */
EXTERN VOID teuprep();			/* 0x035a0 -- terundo.c: record the mode, snapshot the map */
EXTERN VOID DLItem();			/* 0x0d890 */
EXTERN BOOLEAN selopen();		/* 0x15428 -- the Open file selector */
EXTERN VOID delfile();			/* 0x1544a -- pick a file of this type, Fdelete it */
EXTERN BOOLEAN selsave();		/* 0x154ae */
EXTERN VOID kbwait();			/* 0x15792 -- drain, wait for a stroke, drain */
EXTERN VOID fldclr();			/* 0x2041a -- clear bit 7 of all 4096 cells */
EXTERN WORD vwleft();			/* 0x20490 -- viewport's left column */
EXTERN WORD vwtop();			/* 0x204b0 -- viewport's top row */
EXTERN VOID drwfld();			/* 0x2059e */
EXTERN BYTE fldok();			/* 0x21904 -- may this square take a tank? */
EXTERN VOID mapset();			/* 0x21d16 -- set the view origin */
EXTERN BYTE rdfld();			/* 0x21d3e */
EXTERN VOID mapdraw();			/* 0x21dee */
EXTERN VOID msgwait();			/* 0x23b68 */
EXTERN BOOLEAN prnask();		/* 0x23ce4 */
EXTERN VOID prnopen();			/* 0x23ea8 */
EXTERN VOID prnclos();			/* 0x23edc */
EXTERN VOID prnt();			/* 0x23fda */
EXTERN VOID prncovr();			/* 0x24272 -- the report's cover page */
EXTERN VOID mourest();			/* 0x2b16c */
EXTERN VOID moudraw();			/* 0x2b886 */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID memset();			/* 0x308d4 */

EXTERN BYTE teprchr[];			/* 0x30c1c -- COINED, print character per terrain code */
EXTERN BYTE tetile;			/* 0x3649a -- temode.c */
EXTERN WORD tebsel;			/* 0x364a0 -- terscr.c */
EXTERN BYTE tebdirt;			/* 0x364a4 -- temode.c */
EXTERN BYTE teshblk;			/* 0x364a6 -- terscr.c */
EXTERN BYTE tefdirt;			/* 0x364a8 -- temode.c */
EXTERN BYTE teuop;			/* 0x364aa -- terundo.c */
EXTERN BYTE *blkbuf;			/* 0x364ac -- forty 25-byte terrain blocks */
EXTERN BYTE teblk;			/* 0x364b0 -- COINED, the current block */
EXTERN BYTE teplop;			/* 0x364b6 -- terundo.c */
EXTERN WORD otebsel;			/* 0x364b8 -- terscr.c */
EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN WORD omapx;			/* 0x38f16 -- write-only shadow of mapx */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE currow;			/* 0x390e2 -- viewport centre row */
EXTERN BYTE curcol;			/* 0x39142 -- viewport centre column */
EXTERN WORD omapy;			/* 0x39efc -- write-only shadow of mapy */
EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

VOID tefload()
{
	BYTE	name[80];

	nxtscr = -1;
	if (tefdirt && !tesave(0)) {
		return;
	}
	if (selopen("FLD", name)) {
		strcpy(simname, name);
		if (fileact(2, name, 0, rdfld, (BYTE) -1)) {
			fldclr();
			tefdirt = 0;
			currow = curcol = 1;
			mapset(0, 0);
		}
	}
}

BYTE tefsave()
{
	WORD	y;
	WORD	x;
	WORD	n;
	BYTE	name[80];

	nxtscr = -1;
	fldclr();
	n = 0;
	for (y = 1; y < 63 && n < 30; y++)
		for (x = 1; x < 63 && n < 30; x++)
			if (fldok(y, x, -1))
				n++;
	if (n < 30) {
		msgwait("Invalid Battlefield!", "Must have thirty",
			"spaces for tanks.", "Any stroke to exit.");
		return (FALSE);
	}
	if (selsave("FLD", name)) {
		strcpy(simname, name);
		if (fileact(2, name, 4, tewrfld, (BYTE) -1))
			tefdirt = 0;
	}
	return ((BYTE) -1);
}

VOID tefdel()
{
	delfile("FLD", 0L);
	nxtscr = -1;
}

VOID tefprt()
{
	WORD	y;
	WORD	x;
	BYTE	row[70];
	BYTE	margin[10];

	if (prnask("Battlefield")) {
		prnopen(0);
		prncovr();
		memset(margin, 10, 32);
		row[64] = 0;
		for (y = 0; y < 64; y++) {
			for (x = 0; x < 64; x++)
				row[x] = teprchr[fldmap[y][x]];
			prnt("%s", margin);
		}
		prnclos();
	}
	nxtscr = -1;
}

VOID tesatvw()
{
	mourest();
	mapdraw();
	kbwait();
	drwfld(teshblk, (BYTE) -1);
	moudraw();
}

VOID tefillm(clear)
BYTE	clear;
{
	BYTE	y;
	BYTE	x;

	if (!clear)
		teuop = 2;
	else
		teuop = 3;
	teuprep();
	for (y = 1; y < 63; y++)
		for (x = 1; x < 63; x++)
			fldmap[y][x] = tetile;
	if (clear) {
		currow = curcol = 1;
		DLItem(2, 32, 0);
		DLItem(3, 32, 0);
		omapx = omapy = 0;
	}
	if (nxtscr >= 0)
		drwfld(teshblk, (BYTE) -1);
}

VOID tefills()
{
	BYTE	top;
	BYTE	left;
	BYTE	y;
	BYTE	x;

	teuop = 4;
	teuprep();
	for (y = top = vwtop(); y < top + 9; y++)
		for (x = left = vwleft(); x < left + 9; x++)
			if (y >= 1 && y < 63 && x >= 1 && x < 63)
				fldmap[y][x] = tetile;
	drwfld(teshblk, (BYTE) -1);
	tefdirt = (BYTE) -1;
}

VOID teclrm()
{
	BYTE	save;

	save = tetile;
	tetile = 0;
	tefillm((BYTE) -1);
	tetile = save;
}

VOID tebload()
{
	BYTE	name[80];

	nxtscr = -1;
	if (tebdirt && !tesave(1)) {
		return;
	}
	if (selopen("BLK", name)) {
		if (fileact(2, name, 0, terdblk, (BYTE) -1)) {
			tebdirt = 0;
			teblk = 0;
			tebsel = otebsel = 0;
		}
	}
}

VOID tebsave()
{
	BYTE	name[80];

	nxtscr = -1;
	if (selsave("BLK", name)) {
		if (fileact(2, name, 4, tewrblk, (BYTE) -1))
			tebdirt = 0;
	}
}

VOID tebdel()
{
	delfile("BLK", 0L);
	nxtscr = -1;
}

VOID tebclr()
{
	BYTE	blank;

	blank = 0 == teplop;
	teuop = 9;
	teuprep();
	memset(&BLKCELL(BLOCK(teblk), 0, 0), 25, -1);
	tepalet(blank);
	if (teplop == 1)
		drwfld(teshblk, (BYTE) -1);
	return;
}

VOID tecpclr()
{
	if (teplop == 0) {
		fldclr();
		drwfld(teshblk, (BYTE) -1);
	}
	return;
}
