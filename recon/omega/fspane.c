/*
 * FSPANE.C - the list pane's refresh, button, pick and open, at
 * 0x1460c..0x1493e (818 bytes).  Four link a6 frames, no tail gap, no .data.
 *
 *   fsreset (0x1460c)  rescan and redraw the pane: drive menu count, selection
 *                      back to line 0 (-1 when empty), scroll bar reset.
 *                      Called from 0x14bd0, 0x14c24, fsenter 0x14e76, fsext.
 *   fsbutn  (0x14760)  the Open/Delete/Save button: enter a directory, else
 *                      DLItem(item, 21).
 *   fspick  (0x14786)  select line n: move the mark-4 highlight.
 *   fsopen  (0x147f0)  open the selected line: a directory (marker 26) goes
 *                      to fsbutn; the six-row pane toggles items 21/20; the
 *                      selector copies the name, less its "  " indent and
 *                      newline, into the "Save As:" buffer 3.
 *
 * EdDisplay is the binary's own ("No window in EdDisplay"), copyrgn likewise
 * ("Invalid mark %d to copyrgn").  COINED: fsreset, DLGet, eddelc, edchar,
 * edgoto, edmove, ednextl, edbol, edsetmk, edcursw, dskmenu.  fsenter 0x14e22
 * is committed tnkpane.c's; this file first called it fschdir.
 * (0x11706 was first declared here as edcurs, but that name belongs to the
 * forwarder at 0x14f4e that simclik.c calls; this file calls 0x11706
 * directly, so it is edcursw.)
 *
 * Flags: baseline plus c168 -@addk -W -Q.  -@addk keeps `fsitem + 0'.
 */
#include "portab.h"

#include "dialog.h"
/*
 * edchar() returns a BYTE, but the calls here were compiled against
 * a WORD declaration; EDCHAR_WORD keeps edinsdel.h from declaring it BYTE.
 */
#define EDCHAR_WORD
EXTERN WORD edchar();			/* 0x10842 */

#include "dlgpoll.h"
#include "dsknum.h"
#include "eddisp.h"
#include "edinsdel.h"
#include "editor.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "fsinit.h"
#include "fspane.h"
#include "fsstep.h"
#include "menu.h"
#include "mnuset.h"
#include "stdlib.h"
#include "tile.h"
#include "tmouse.h"
#include "tnkpane.h"

VOID fsreset()
{
	Tmouse(TG_ALWAYS, PTR_BUSY);
	mnuset(&dskmenu, 0, MA_COUNT, dsknum(selblk));
	DLItem(fsitem + FP_PATH, DA_W, 1);
	edcursw(0);
	fscur = 0;
	fsscan(fsfilt);
	edmark(MK_START);
	if (edlines() <= 0)
		fscur = -1;
	else {
		ednextl();
		edsetmk(MK_ANCHOR);
		edmark(MK_START);
		edcursw((BYTE) -1);
	}
	if (fsrows == 6)
		DLItem(fsitem + FP_ACTION,
		    edlines() > 0 ? DC_DISABLED : DS_DISABLED);
	DLItem(fsitem + FP_SCROLL, DA_VALUE, 0);
	DLItem(fsitem + FP_SCROLL, DA_W, max(1, edlines() - fsrows + 1));
	EdScroll(0, 0);
	EdDisplay(0);
}

VOID fsbutn(item)
WORD item;
{
	if (fsenter(item))
		DLItem(item, DS_CLOSE);
}

VOID fspick(n)
WORD n;
{
	if (n != fscur) {
		fscur = n;
		edcursw(0);
		edgoto(fscur + 1);
		edsetmk(MK_ANCHOR);
		edbol();
		edcursw((BYTE) -1);
		EdDisplay((BYTE) -1);
	}
}

VOID fsopen(item)
WORD item;
{
	if ((BYTE) edchar() == 26)
		fsbutn(item);
	else if (fsrows == 6) {
		DLItem(fsitem + FP_ACTION, DM_RUN);
		if (DLGet(fsitem + FP_ACTION, DS_CLOSE))
			DLItem(item, DS_CLOSE);
		if (DLGet(fsitem + FP_ACTION, DS_EXIT))
			DLItem(item, DS_EXIT);
	} else {
		edsel(EB_FIELD);
		edcursw(0);
		edmark(MK_START);
		delrgn(MK_END);
		edsel(EB_LIST);
		copyrgn(MK_ANCHOR, EB_FIELD);
		edsel(EB_FIELD);
		edmove(-1);
		eddelc();
		edsetmk(MK_ANCHOR);
		edmark(MK_START);
		eddelc();
		eddelc();
		edcursw((BYTE) -1);
		EdDisplay((BYTE) -1);
		edsel(EB_LIST);
	}
}
