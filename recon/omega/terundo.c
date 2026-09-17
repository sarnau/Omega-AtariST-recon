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
#include "commons.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "drwfld.h"
#include "menu.h"
#include "mnuitem.h"
#include "tepalet.h"
#include "terscr.h"
#include "terundo.h"
#include "txtpane.h"

VOID teundmn()
{
	WORD op;

	mnuitem(MB_FIELDEDIT, BED_UNDO, MA_ENABLE);
	op = teuop;
	if (teredo)
		op -= UO_UNDONE;
	switch (op) {
	case UO_NONE:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_DISABLE);
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Can't Undo");
		break;
	case UO_FILLMAP:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Undo Fill Map");
		break;
	case UO_FILLSCR:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Undo Fill Screen");
		break;
	case UO_CLEARMAP:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Undo Clear Map");
		break;
	case UO_CLEARBLK:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Undo Clear Block");
		break;
	case UO_TILEPLOP:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Undo Tile Plop");
		break;
	case UO_BLOCKPLOP:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Undo Block Plop");
		break;
	case UO_PEN:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Undo Pen Down");
		break;
	case UO_COPYBLK:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Undo Copy Block");
		break;
	case UO_UNDONE + UO_FILLMAP:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Redo Fill Map");
		break;
	case UO_UNDONE + UO_FILLSCR:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Redo Fill Screen");
		break;
	case UO_UNDONE + UO_CLEARMAP:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Redo Clear Map");
		break;
	case UO_UNDONE + UO_CLEARBLK:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Redo Clear Block");
		break;
	case UO_UNDONE + UO_TILEPLOP:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Redo Tile Plop");
		break;
	case UO_UNDONE + UO_BLOCKPLOP:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Redo Block Plop");
		break;
	case UO_UNDONE + UO_PEN:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Redo Pen Down");
		break;
	case UO_UNDONE + UO_COPYBLK:
		mnuitem(MB_FIELDEDIT, BED_UNDO, MA_TEXT, "Redo Copy Block");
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
	teuop = UO_NONE;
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
		DLItem(TE_MAPX, DA_VALUE, x);
		DLItem(TE_MAPY, DA_VALUE, y);
	}
}

VOID teuprep()
{
	teupos(0);
	teumode = temode;
	teuplop = teplop;
	if (teuop != (BYTE) teumark(0) || teuop == UO_PEN)
		undocpy(0);
	(BYTE) teumark((BYTE) -1);
	teundmn();
}

BYTE teundo()
{
	if (!temode && teumode && teuop != UO_BLOCKPLOP
	    && teuop != UO_UNDONE + UO_BLOCKPLOP)
		teuop = UO_NONE;
	else if (teuop < UO_UNDONE) {
		teuop += UO_UNDONE;
		teredo = 0;
	} else
		teredo = teredo == 0;
	teumark((BYTE) -1);
	teundmn();
	if (teuop == UO_NONE)
		return (0);
	teupos((BYTE) -1);
	undocpy((BYTE) -1);
	omapx = mapx;
	omapy = mapy;
	drwfld(teshblk, (BYTE) -1);
	tepalet((BYTE) -1);
	return ((BYTE) -1);
}
