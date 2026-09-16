/*
 * TERUNDO.C - the terrain editor's Undo/Redo, at 0x03224..0x03704
 * (1248 bytes, six link a6 frames, no tail gap), and 332 bytes of .data
 * at 0x30da8..0x30ef4: the eighteen Edit-menu labels "Can't Undo" ..
 * "Redo Copy Block", then teundmn's 64-byte -T jump table.
 *
 *   0x03224  teundmn  658  label Edit item 1 from the last undoable op
 *   0x034b6  teumark   30  set (arg != 0) and return the op last recorded
 *   0x034d4  tereset   62  forget the undo state, snapshot the map
 *   0x03512  teupos   142  swap the saved viewport/cursor with the live one
 *   0x035a0  teuprep 108  about to edit: record mode and snapshot the map
 *   0x0360c  teundo   248  Edit > Undo/Redo: swap the map with its copy
 *
 * teuop holds the last undoable operation -- 2 Fill Map, 3 Clear Map,
 * 4 Fill Screen, 5 Tile Plop, 6 Pen Down, 7 Block Plop, 9 Clear Block,
 * 10 Copy Block -- plus 20 once it has been undone (the Redo labels).
 * teredo flips on every undo after the first, and teundmn subtracts the 20
 * again while it is set.  teundmn's switch is a dense c068 -T table (0..30,
 * slot 31 the default); the `default: ;' puts the default label on the
 * body's closing bra, where the table points, and as68 -D keeps the breaks
 * in front of it word-sized.
 *
 * WHERE THE FILE ENDS.  undocpy 0x3704 (txtpane.c) is called only from
 * here.  Appended to this source -- undocpy alone, or the whole of
 * txtpane.c under the union of both command lines -- it builds
 * byte-identical, text and .data (weak evidence; no flag conflict).  But
 * the six bytes after this file's table, 0x30ef4..0x30efa (txtrule.c's
 * txtfast and txttime, defined nowhere yet), are initialised data, and
 * c068 emits initialised data where it stands and this file's literals and
 * -L table at the end: in one file with this code they would come FIRST.
 * So the file that defines them starts after this one's data -- at undocpy
 * or at txtopen 0x3750; the data cannot say which.
 *
 * NAMES.  tereset 0x34d4, tepalet 0x2c32, temode 0x3649e and teshblk
 * 0x364a6 are terscr.c's (PROVISIONAL there, kept).  COINED: teundmn,
 * teumark, teupos, teuprep, teundo; data teuop, teredo, teulast, teumode
 * (temode when the op was recorded), teplop / teuplop (a mode flag and its
 * recorded copy), teux / teuy / teurow / teucol (the saved viewport and
 * cursor).  Ghidra's names: undo_menu_update, undo_action_done,
 * undo_block, Dlg_swap_tile_position_state, undo_prepare_battlefield,
 * menu_cmd_4_1_undo.
 *
 * teumark is WORD on purpose although it returns a byte: the ext.w after
 * two of its calls comes from a (BYTE) cast on the result, which c068
 * drops when the function is BYTE (login.c); -1 keeps the return a bare
 * move.b.
 *
 * FLAGS: c068 -s -T -c -L; c168 base plus -1 -W -@relvh; as68 -D.
 *   -T  the switch table;  -L  the table after the literals, as the image
 *   -c  teupos's BYTE locals at -1/-2;  -W  the widened (BYTE) -1 arguments
 *   -1  teumark's bare move.b return
 *   -@relvh  teuprep's `teuop != (BYTE) teumark(0)': call, move.l d0,d1,
 *       load, cmp.b d1,d0.  NEEDS A c168 CHANGE: -@relvh's row printed a
 *       word cmp for two chars; it now compares at byte width when both
 *       operands are char (smatch.c, TEITHER).  All committed modules
 *       build unchanged with it.
 *   -D  word-sized breaks across the table's labels
 */
#include "portab.h"
#include "menu.h"

EXTERN VOID undocpy();			/* 0x03704 -- txtpane.c, undo copy of fldmap/blkbuf */
EXTERN VOID DLItem();			/* 0x0d890 */
EXTERN VOID drwfld();			/* 0x2059e */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN VOID tepalet();			/* 0x02c32 -- terscr.c's PROVISIONAL name */

EXTERN WORD mapx;			/* 0x38f1a -- viewport column, 0-based */
EXTERN WORD mapy;			/* 0x390d4 -- viewport row, 0-based */
EXTERN WORD omapx;			/* 0x38f16 -- write-only shadow of mapx */
EXTERN WORD omapy;			/* 0x39efc -- write-only shadow of mapy */
EXTERN BYTE currow;			/* 0x390e2 -- viewport centre row */
EXTERN BYTE curcol;			/* 0x39142 -- viewport centre column */

EXTERN BYTE teuplop;			/* 0x3649c -- COINED, teplop when recorded */
EXTERN BYTE temode;			/* 0x3649e -- terscr.c's: 0 map, 1 blocks */
EXTERN BYTE teshblk;			/* 0x364a6 -- terscr.c's: display blocks */
EXTERN BYTE teuop;			/* 0x364aa -- COINED, last undoable op, +20 undone */
EXTERN BYTE teumode;			/* 0x364b2 -- COINED, temode when recorded */
EXTERN BYTE teredo;			/* 0x364b4 -- COINED, redo toggle */
EXTERN BYTE teplop;			/* 0x364b6 -- COINED */
EXTERN BYTE teulast;			/* 0x364c2 -- COINED, op teumark recorded */
EXTERN WORD teuy;			/* 0x364c4 -- COINED, saved mapy */
EXTERN WORD teux;			/* 0x364c6 -- COINED, saved mapx */
EXTERN BYTE teucol;			/* 0x364c8 -- COINED, saved curcol */
EXTERN BYTE teurow;			/* 0x364ca -- COINED, saved currow */

VOID teundmn()
{
	WORD op;

	mnuitem(4, 1, MA_ENABLE);
	op = teuop;
	if (teredo)
		op -= 20;
	switch (op) {
	case 0:
		mnuitem(4, 1, MA_DISABLE);
		mnuitem(4, 1, MA_TEXT, "Can't Undo");
		break;
	case 2:
		mnuitem(4, 1, MA_TEXT, "Undo Fill Map");
		break;
	case 4:
		mnuitem(4, 1, MA_TEXT, "Undo Fill Screen");
		break;
	case 3:
		mnuitem(4, 1, MA_TEXT, "Undo Clear Map");
		break;
	case 9:
		mnuitem(4, 1, MA_TEXT, "Undo Clear Block");
		break;
	case 5:
		mnuitem(4, 1, MA_TEXT, "Undo Tile Plop");
		break;
	case 7:
		mnuitem(4, 1, MA_TEXT, "Undo Block Plop");
		break;
	case 6:
		mnuitem(4, 1, MA_TEXT, "Undo Pen Down");
		break;
	case 10:
		mnuitem(4, 1, MA_TEXT, "Undo Copy Block");
		break;
	case 22:
		mnuitem(4, 1, MA_TEXT, "Redo Fill Map");
		break;
	case 24:
		mnuitem(4, 1, MA_TEXT, "Redo Fill Screen");
		break;
	case 23:
		mnuitem(4, 1, MA_TEXT, "Redo Clear Map");
		break;
	case 29:
		mnuitem(4, 1, MA_TEXT, "Redo Clear Block");
		break;
	case 25:
		mnuitem(4, 1, MA_TEXT, "Redo Tile Plop");
		break;
	case 27:
		mnuitem(4, 1, MA_TEXT, "Redo Block Plop");
		break;
	case 26:
		mnuitem(4, 1, MA_TEXT, "Redo Pen Down");
		break;
	case 30:
		mnuitem(4, 1, MA_TEXT, "Redo Copy Block");
		break;
	default:
		;
	}
}

WORD teumark(set)
BYTE set;
{
	if (set)
		teulast = teuop;
	return (teulast);
}

VOID tereset()
{
	teuop = 0;
	(BYTE) teumark((BYTE) -1);
	teuplop = 1;
	teumode = 0;
	undocpy(0);
	teundmn();
}

VOID teupos(swap)
BYTE swap;
{
	BYTE row;
	BYTE col;
	WORD x;
	WORD y;

	x = teux;
	y = teuy;
	teux = mapx;
	teuy = mapy;
	row = teurow;
	col = teucol;
	teurow = currow;
	teucol = curcol;
	if (swap) {
		currow = row;
		curcol = col;
		DLItem(2, 32, x);
		DLItem(3, 32, y);
	}
}

VOID teuprep()
{
	teupos(0);
	teumode = temode;
	teuplop = teplop;
	if (teuop != (BYTE) teumark(0) || teuop == 6)
		undocpy(0);
	(BYTE) teumark((BYTE) -1);
	teundmn();
}

BYTE teundo()
{
	if (!temode && teumode && teuop != 7 && teuop != 27)
		teuop = 0;
	else if (teuop < 20) {
		teuop += 20;
		teredo = 0;
	} else
		teredo = teredo == 0;
	teumark((BYTE) -1);
	teundmn();
	if (teuop == 0)
		return (0);
	teupos((BYTE) -1);
	undocpy((BYTE) -1);
	omapx = mapx;
	omapy = mapy;
	drwfld(teshblk, (BYTE) -1);
	tepalet((BYTE) -1);
	return ((BYTE) -1);
}
