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
 * literals, no .data of its own: 0x30c7e (teptile, initialised 0xff) sits in
 * the table block at 0x30c1c..0x30ce1 that terscr.c says the editor's file
 * owns, and is declared here.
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

/*
 * One cell of a 5x5 terrain block, given the block's first byte.  The
 * operands are added innermost first and each is long, which is the order
 * the image computes them in (0x2432 here; 0x1d40 and 0x2520 do the same
 * with a real block number and row).
 */
#define BLKCELL(base, r, c)	(*((LONG) (c) + ((LONG) (r) * 5 + (base))))

EXTERN VOID tepen();			/* 0x00fc0 -- PROVISIONAL, set teplop and option 16 */
EXTERN VOID tesetmd();			/* 0x0100e -- PROVISIONAL, set temode */
EXTERN VOID temnuf();			/* 0x01534 -- PROVISIONAL (terscr.c) */
EXTERN VOID temnub();			/* 0x015c4 -- PROVISIONAL (terscr.c) */
EXTERN VOID teplmnu();			/* 0x0163a -- PROVISIONAL, menu 4 items 6/7 */
EXTERN WORD tesave();			/* 0x01680 -- PROVISIONAL, offer to save map (0) or blocks (1) */
EXTERN VOID m2i1();			/* 0x0178e -- PROVISIONAL, menu 2 item 1 */
EXTERN VOID m2i2();			/* 0x01826 -- PROVISIONAL, menu 2 item 2 */
EXTERN VOID m2i3();			/* 0x01918 -- PROVISIONAL, menu 2 item 3 */
EXTERN VOID m2i4();			/* 0x01938 -- PROVISIONAL, menu 2 item 4 */
EXTERN VOID m2i6();			/* 0x019f6 -- PROVISIONAL, menu 2 item 6 */
EXTERN VOID m2i8();			/* 0x01a30 -- PROVISIONAL, menu 2 item 8 */
EXTERN VOID m2i9();			/* 0x01b16 -- PROVISIONAL, menu 2 item 9 */
EXTERN VOID m2i10();			/* 0x01bf6 -- PROVISIONAL, menu 2 item 10 */
EXTERN VOID m3i1();			/* 0x01c24 -- PROVISIONAL, menu 3 item 1 */
EXTERN VOID m3i2();			/* 0x01ca0 -- PROVISIONAL, menu 3 item 2 */
EXTERN VOID m3i3();			/* 0x01cf0 -- PROVISIONAL, menu 3 item 3 */
EXTERN VOID m3i5();			/* 0x01d10 -- PROVISIONAL, menu 3 item 5 */
EXTERN VOID m3i6();			/* 0x01dba -- PROVISIONAL, menu 3 item 6 */
EXTERN VOID telabls();			/* 0x02816 -- PROVISIONAL (terscr.c) */
EXTERN VOID tecell();			/* 0x02862 -- PROVISIONAL (terscr.c) */
EXTERN VOID tepalet();			/* 0x02c32 -- PROVISIONAL (terscr.c) */
EXTERN VOID tereset();			/* 0x034d4 -- PROVISIONAL (terscr.c) */
EXTERN VOID teuprep();			/* 0x035a0 -- terundo.c: record the mode, snapshot the map */
EXTERN BYTE teundo();			/* 0x0360c -- terundo.c: Edit > Undo/Redo */
EXTERN VOID DLItem();			/* 0x0d890 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID fldclr();			/* 0x2041a -- clear bit 7 of all 4096 cells */
EXTERN VOID drwbeg();			/* 0x20470 */
EXTERN VOID drwfld();			/* 0x2059e */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN WORD mnusel();			/* 0x2293a */
EXTERN VOID dokey();			/* 0x23832 */
EXTERN VOID memset();			/* 0x308d4 */

EXTERN BYTE teptile;			/* 0x30c7e -- COINED, initialised -1 */
EXTERN BYTE tetile;			/* 0x3649a -- COINED */
EXTERN BYTE temode;			/* 0x3649e -- terscr.c: 0 map, 1 blocks */
EXTERN WORD tebsel;			/* 0x364a0 -- terscr.c */
EXTERN WORD tefsel;			/* 0x364a2 -- terscr.c */
EXTERN BYTE tebdirt;			/* 0x364a4 -- COINED */
EXTERN BYTE teshblk;			/* 0x364a6 -- terscr.c */
EXTERN BYTE tefdirt;			/* 0x364a8 -- COINED */
EXTERN BYTE teuop;			/* 0x364aa -- terundo.c */
EXTERN BYTE *blkbuf;			/* 0x364ac -- forty 25-byte terrain blocks */
EXTERN BYTE teplop;			/* 0x364b6 -- terundo.c */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE currow;			/* 0x390e2 -- viewport centre row */
EXTERN BYTE curcol;			/* 0x39142 -- viewport centre column */
EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

VOID temodst(n, valp)
WORD	n;
WORD	*valp;
{
	tepen(1);
	fldclr();
	drwbeg();
	Tdraw(8000, 8000, 2, temode == 0 ? 0 : 1);
	DLItem(4, 36, n);
	DLItem(4, 35, valp);
	DLItem(2, 1);
	DLItem(3, 1);
	DLItem(4, 1);
	telabls();
	tecell();
	tepalet(0);
	drwfld(teshblk, (BYTE) -1);
}

VOID temapmd()
{
	if (temode == 1) {
		if (teuop == 9 || teuop == 10 || teuop == 29 || teuop == 30)
			tereset();
		tesetmd(0);
		temodst(24, &tefsel);
		DLItem(6, 36, 44);
		temnuf();
	}
	return;
}

VOID teblkmd()
{
	if (temode == 0) {
		tesetmd(1);
		temodst(40, &tebsel);
		DLItem(6, 36, 48);
		temnub();
	}
	return;
}

VOID teplot()
{
	if (teplop == 1) {
		if (tetile != teptile || teuop == 26) {
			teuop = 6;
			teuprep();
			teptile = tetile;
		}
		tepen(0);
		fldmap[currow][curcol] = tetile;
		drwfld(teshblk, (BYTE) -1);
		teplmnu((BYTE) -1);
	}
	return;
}

VOID tepenon()
{
	if (teplop == 0) {
		tepen(1);
		fldclr();
		drwfld(teshblk, (BYTE) -1);
		mnuitem(4, 7, 18);
		if (temode == 0)
			teplmnu(0);
		else {
			mnuitem(4, 8, 26);
			mnuitem(3, 6, 16);
		}
	}
	return;
}

VOID tepenof()
{
	if (teplop == 1) {
		tepen(0);
		mnuitem(4, 7, 26);
		mnuitem(4, 8, 18);
		mnuitem(3, 6, 24);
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
	case 1:
		dokey(item);
		break;
	case 2:
		switch (item) {
		case 1:
			m2i1();
			break;
		case 2:
			m2i2();
			break;
		case 3:
			m2i3();
			break;
		case 4:
			m2i4();
			break;
		case 6:
			m2i6();
			break;
		case 8:
			m2i8(0);
			break;
		case 9:
			m2i9();
			break;
		case 10:
			m2i10();
			break;
		case 11:
			nxtscr = 2;
		}
		break;
	case 3:
		switch (item) {
		case 1:
			m3i1();
			break;
		case 2:
			m3i2();
			break;
		case 3:
			m3i3();
			break;
		case 5:
			m3i5();
			break;
		case 6:
			m3i6();
		}
		break;
	case 4:
		switch (item) {
		case 1:
			teundo();
			break;
		case 3:
			temapmd();
			break;
		case 4:
			teblkmd();
			break;
		case 6:
			teplot();
			break;
		case 7:
			tepenon();
			break;
		case 8:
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

	for (row = 0; row < 64; row++)
		for (col = 0; col < 64; col++)
			fldmap[row][col] = notedge(row, col) ? 0 : 82;
	memset(&BLKCELL(blkbuf, 0, 0), 1000, -1);
}
