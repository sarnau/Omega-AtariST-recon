/*
 * TEFILE.C - the terrain editor's Battlefield and Block menus, at
 * 0x0178e..0x01df2 (1636 bytes, thirteen link a6 frames, no tail gap), and
 * its 118 bytes of literals at 0x30d0c..0x30d82 ("FLD", "Invalid
 * Battlefield!" .. "BLK").
 *
 *   0x178e  tefload  152  Battlefield > Load: offer to save a dirty map,
 *                         pick a .FLD, read it (rdfld), clear the tank bits
 *   0x1826  tefsave  242  Battlefield > Save: refuse unless thirty squares
 *                         can take a tank; pick a name, write it (tefldwr)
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
 *   0x1c24  tebload  124  Block > Load (.BLK, teblkrd)
 *   0x1ca0  tebsave   80  Block > Save (teblkwr)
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
 * tebload, tebsave, tebdel, tebclr, tecpclr.  The fileact callbacks
 * teblkrd 0x16f2 / tefldwr 0x1726 / teblkwr 0x175a and teblkno 0x364b0 are
 * tedctl.c's.  COINED for externs: teprchr 0x30c1c (the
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
#include "commons.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "drwfld.h"
#include "fileact.h"
#include "filesel.h"
#include "fldclr.h"
#include "fldok.h"
#include "kbwait.h"
#include "mapdraw.h"
#include "mapset.h"
#include "moudraw.h"
#include "mouplot.h"
#include "msgwait.h"
#include "prnask.h"
#include "prnclos.h"
#include "prncovr.h"
#include "prnopen.h"
#include "prnt.h"
#include "rdfld.h"
#include "string.h"
#include "tedctl.h"
#include "tefile.h"
#include "tepalet.h"
#include "terscr.h"
#include "terundo.h"
#include "vwleft.h"
#include "vwtop.h"

/*
 * One cell of a 5x5 terrain block, given the block's first byte -- temode.c's
 * macro, verbatim.  BLOCK is the first byte of block n.
 */
#define BLKCELL(base, r, c)	(*((LONG) (c) + ((LONG) (r) * 5 + (base))))
#define BLOCK(n)		((LONG) (n) * 25 + blkbuf)

VOID tefload()
{
	BYTE	name[80];

	nxtscr = NX_REPAINT;
	if (tefdirt && !tesave(0)) {
		return;
	}
	if (selopen("FLD", name)) {
		strcpy(simname, name);
		if (fileact(DISK_USER, name, FA_READ, rdfld, (BYTE) -1)) {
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

	nxtscr = NX_REPAINT;
	fldclr();
	n = 0;
	for (y = 1; y < MAPLAST && n < 30; y++)
		for (x = 1; x < MAPLAST && n < 30; x++)
			if (fldok(y, x, -1))
				n++;
	if (n < 30) {
		msgwait("Invalid Battlefield!", "Must have thirty",
			"spaces for tanks.", "Any stroke to exit.");
		return (FALSE);
	}
	if (selsave("FLD", name)) {
		strcpy(simname, name);
		if (fileact(DISK_USER, name, FA_CREATE, tefldwr, (BYTE) -1))
			tefdirt = 0;
	}
	return ((BYTE) -1);
}

VOID tefdel()
{
	delfile("FLD", 0L);
	nxtscr = NX_REPAINT;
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
		row[MAPSIZE] = 0;
		for (y = 0; y < MAPSIZE; y++) {
			for (x = 0; x < MAPSIZE; x++)
				row[x] = teprchr[fldmap[y][x]];
			prnt("%s", margin);
		}
		prnclos();
	}
	nxtscr = NX_REPAINT;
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
		teuop = UO_FILLMAP;
	else
		teuop = UO_CLEARMAP;
	teuprep();
	for (y = 1; y < MAPLAST; y++)
		for (x = 1; x < MAPLAST; x++)
			fldmap[y][x] = tetile;
	if (clear) {
		currow = curcol = 1;
		DLItem(TE_MAPX, DA_VALUE, 0);
		DLItem(TE_MAPY, DA_VALUE, 0);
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

	teuop = UO_FILLSCR;
	teuprep();
	for (y = top = vwtop(); y < top + MAPVIEW; y++)
		for (x = left = vwleft(); x < left + MAPVIEW; x++)
			if (y >= 1 && y < MAPLAST && x >= 1 && x < MAPLAST)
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

	nxtscr = NX_REPAINT;
	if (tebdirt && !tesave(1)) {
		return;
	}
	if (selopen("BLK", name)) {
		if (fileact(DISK_USER, name, FA_READ, teblkrd, (BYTE) -1)) {
			tebdirt = 0;
			teblkno = 0;
			tebsel = otebsel = 0;
		}
	}
}

VOID tebsave()
{
	BYTE	name[80];

	nxtscr = NX_REPAINT;
	if (selsave("BLK", name)) {
		if (fileact(DISK_USER, name, FA_CREATE, teblkwr, (BYTE) -1))
			tebdirt = 0;
	}
}

VOID tebdel()
{
	delfile("BLK", 0L);
	nxtscr = NX_REPAINT;
}

VOID tebclr()
{
	BYTE	blank;

	blank = TEP_COPY == teplop;
	teuop = UO_CLEARBLK;
	teuprep();
	memset(&BLKCELL(BLOCK(teblkno), 0, 0), 25, -1);
	tepalet(blank);
	if (teplop == TEP_PLOP)
		drwfld(teshblk, (BYTE) -1);
	return;
}

VOID tecpclr()
{
	if (teplop == TEP_COPY) {
		fldclr();
		drwfld(teshblk, (BYTE) -1);
	}
	return;
}
