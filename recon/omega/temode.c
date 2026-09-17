/*
 * TEMODE.C - the terrain editor's menu dispatcher and its mode switches,
 * at 0x01df2..0x02454 (1634 bytes, ten link a6 frames, no tail gap).
 *
 *   0x1df2  temodst  214  redraw the editor for a mode: tepen(1), clear the
 *                         tank flags, panel background (temode ? 1 : 0),
 *                         point the selector dialog at (n, &sel), relabel
 *   0x1ec8  temapmd  140  menu 4/3: blocks -> battlefield mode
 *   0x1f54  teblkmd   80  menu 4/4: battlefield -> blocks mode
 *   0x1fa4  teplot   170  menu 4/6: only in pen mode -- record undo action 6
 *                         unless the tile is the one last laid, leave pen
 *                         mode, lay the current tile under the cursor
 *   0x204e  tepenon  156  menu 4/7: set the pen mode, check item 7
 *   0x20ea  tepenof  120  menu 4/8: clear it, check item 8
 *   0x2162  tesavck   74  on leaving: offer to save a dirty map (0x364a8)
 *                         and dirty blocks (0x364a4); a TRUE answer puts
 *                         nxtscr back (called from terscr, 0xf62)
 *   0x21ac  temenu   444  mnusel's (menu << 8) + item, four menus (0xf4c)
 *   0x2368  notedge   78  row and col both in 1..62 -- a square off the
 *                         border; also called at 0x268e, 0x2738, 0x30fc
 *   0x23b6  teblkin  158  new battlefield: border squares 82, the rest 0;
 *                         all 1000 block bytes -1 (called from 0xbde)
 *
 * CALLERS (jsr scan plus a longword scan of text+data): temodst only from
 * temapmd/teblkmd; the six menu-4 handlers only from temenu; tesavck
 * (0xf62), temenu (0xf4c) and teblkin (0xbde) only from terscr.c.  No string
 * literals, no .data of its own: 0x30c7e (teptile, initialised 0) sits in
 * the table block at 0x30c1c..0x30ce1 that terscr.c defines.
 *
 * NAMES.  Defined here, adopted from terscr.c's PROVISIONAL list: tesavck,
 * temenu, teblkin.  COINED: temodst, temapmd, teblkmd, teplot, tepenon,
 * tepenof, notedge; data teptile 0x30c7e (tile the pen last laid), tetile
 * 0x3649a (current tile; the "TILE#" field), teplop 0x364b6 is terundo.c's (set by 0xfc0,
 * which also sets option bit 16); tefdirt 0x364a8, tebdirt 0x364a4.  teuop
 * 0x364aa and the undo calls are terundo.c's.  temode/tefsel/tebsel/teshblk
 * are terscr.c's.  Every other function extern is PROVISIONAL.
 *
 * FLAGS: c068 -s -c; c168 base WITHOUT -q, plus -W -Q -@idx2d -@asgpnr;
 * as68 -j -k -q -r -m -g -c.
 *   -c        the two BYTE loop counters at -1/-2 in a 2-byte frame
 *   no -q     the memset address loads its outer 0L before the inner sum
 *   -W        (BYTE) -1 arguments keep the ext.w
 *   -Q        the ?: argument to Tdraw is built in d0 and pushed once
 *   -@idx2d   fldmap[currow][curcol] = tetile in teplot
 *   -@asgpnr  NEW: fldmap[row][col] = notedge() ? 0 : 82 adds the address
 *             up in d2/d1 above the value in d0 (the kit clobbers d0)
 *   as68 -c   temenu's three inner compare chains keep word breaks
 *
 * SHAPE.  The five handlers that end in a braced if carry an explicit
 * return: its branch to the epilogue is the nop before each unlk (0x1f4e,
 * 0x1f9e, 0x2048, 0x20e4, 0x215c).  tesavck's ifs are unbraced and it has
 * none.  The last case of each inner switch has no break (one bra, not
 * two, before each compare chain).
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "dokey.h"
#include "drwbeg.h"
#include "drwfld.h"
#include "fldclr.h"
#include "menu.h"
#include "mnuitem.h"
#include "mnusel.h"
#include "string.h"
#include "tdraw.h"
#include "teblock.h"
#include "tedctl.h"
#include "tefile.h"
#include "temode.h"
#include "tepalet.h"
#include "terscr.h"
#include "terundo.h"

/*
 * One cell of a 5x5 terrain block, given the block's first byte.  The
 * operands are added innermost first and each is long, which is the order
 * the image computes them in (0x2432 here; 0x1d40 and 0x2520 do the same
 * with a real block number and row).
 */
#define BLKCELL(base, r, c)	(*((LONG) (c) + ((LONG) (r) * 5 + (base))))

VOID temodst(n, valp)
WORD	n;
WORD	*valp;
{
	tepen(TEP_PLOP);
	fldclr();
	drwbeg();
	Tdraw(AT(0), AT(0), TG_PANEL,
	    temode == TEM_TILES ? TED_TILES : TED_BLOCKS);
	DLItem(TE_PALSCR, DA_W, n);
	DLItem(TE_PALSCR, DA_VAR, valp);
	DLItem(TE_MAPX, DM_DRAW);
	DLItem(TE_MAPY, DM_DRAW);
	DLItem(TE_PALSCR, DM_DRAW);
	telabls();
	tecell();
	tepalet(0);
	drwfld(teshblk, (BYTE) -1);
}

VOID temapmd()
{
	if (temode == TEM_BLOCKS) {
		if (teuop == UO_CLEARBLK || teuop == UO_COPYBLK
		    || teuop == UO_UNDONE + UO_CLEARBLK
		    || teuop == UO_UNDONE + UO_COPYBLK)
			tereset();
		tesetmd(TEM_TILES);
		temodst(TE_NTILEROW, &tefsel);
		DLItem(TE_PALETTE, DA_W, TE_PALTILESW);
		temnuf();
	}
	return;
}

VOID teblkmd()
{
	if (temode == TEM_TILES) {
		tesetmd(TEM_BLOCKS);
		temodst(TE_NBLOCK, &tebsel);
		DLItem(TE_PALETTE, DA_W, TE_PALBLOCKW);
		temnub();
	}
	return;
}

VOID teplot()
{
	if (teplop == TEP_PLOP) {
		if (tetile != teptile || teuop == UO_UNDONE + UO_PEN) {
			teuop = UO_PEN;
			teuprep();
			teptile = tetile;
		}
		tepen(TEP_COPY);
		fldmap[currow][curcol] = tetile;
		drwfld(teshblk, (BYTE) -1);
		teplmnu((BYTE) -1);
	}
	return;
}

VOID tepenon()
{
	if (teplop == TEP_COPY) {
		tepen(TEP_PLOP);
		fldclr();
		drwfld(teshblk, (BYTE) -1);
		mnuitem(MB_FIELDEDIT, BED_PLOP, MA_CHECK);
		if (temode == TEM_TILES)
			teplmnu(0);
		else {
			mnuitem(MB_FIELDEDIT, BED_COPY, MA_UNCHECK);
			mnuitem(MB_BLOCK, BLK_CLEARCOPY, MA_DISABLE);
		}
	}
	return;
}

VOID tepenof()
{
	if (teplop == TEP_PLOP) {
		tepen(TEP_COPY);
		mnuitem(MB_FIELDEDIT, BED_PLOP, MA_UNCHECK);
		mnuitem(MB_FIELDEDIT, BED_COPY, MA_CHECK);
		mnuitem(MB_BLOCK, BLK_CLEARCOPY, MA_ENABLE);
		drwfld(teshblk, (BYTE) -1);
	}
	return;
}

VOID tesavck()
{
	WORD	scr;

	scr = nxtscr;
	if (tefdirt && tesave(0))
		nxtscr = scr;
	if (tebdirt && tesave(1))
		nxtscr = scr;
}

VOID temenu()
{
	WORD	sel;
	WORD	item;

	sel = mnusel();
	item = sel & 0xff;
	switch (sel >> 8) {
	case MB_DESK:
		dokey(item);
		break;
	case MB_FIELD:
		switch (item) {
		case BFD_LOAD:
			tefload();
			break;
		case BFD_SAVE:
			tefsave();
			break;
		case BFD_DELETE:
			tefdel();
			break;
		case BFD_PRINT:
			tefprt();
			break;
		case BFD_SATVIEW:
			tesatvw();
			break;
		case BFD_FILLMAP:
			tefillm(0);
			break;
		case BFD_FILLSCR:
			tefills();
			break;
		case BFD_CLEAR:
			teclrm();
			break;
		case BFD_EXIT:
			nxtscr = SCR_MAIN;
		}
		break;
	case MB_BLOCK:
		switch (item) {
		case BLK_LOAD:
			tebload();
			break;
		case BLK_SAVE:
			tebsave();
			break;
		case BLK_DELETE:
			tebdel();
			break;
		case BLK_CLEAR:
			tebclr();
			break;
		case BLK_CLEARCOPY:
			tecpclr();
		}
		break;
	case MB_FIELDEDIT:
		switch (item) {
		case BED_UNDO:
			teundo();
			break;
		case BED_TILES:
			temapmd();
			break;
		case BED_BLOCKS:
			teblkmd();
			break;
		case BED_PEN:
			teplot();
			break;
		case BED_PLOP:
			tepenon();
			break;
		case BED_COPY:
			tepenof();
		}
		break;
	}
}

WORD notedge(row, col)
BYTE	row;
BYTE	col;
{
	return (row > 0 && row < 63 && col > 0 && col < 63);
}

VOID teblkin()
{
	BYTE	row;
	BYTE	col;

	for (row = 0; row < MAPSIZE; row++)
		for (col = 0; col < MAPSIZE; col++)
			fldmap[row][col] = notedge(row, col) ? 0 : TR_EDGE;
	memset(&BLKCELL(blkbuf, 0, 0), 1000, -1);
}
