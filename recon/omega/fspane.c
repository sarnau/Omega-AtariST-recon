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
#include "menu.h"
#include "stdlib.h"

EXTERN VOID DLItem();			/* 0xd890 */
EXTERN BOOLEAN DLGet();			/* 0xd95e */
EXTERN VOID eddelc();			/* 0x1043a */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN VOID copyrgn();			/* 0x1067e */
EXTERN WORD edlines();			/* 0x10816 */
EXTERN WORD edchar();			/* 0x10842 */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN VOID edgoto();			/* 0x10b9c */
EXTERN VOID edmove();			/* 0x10c5e */
EXTERN BOOLEAN ednextl();		/* 0x10d1e */
EXTERN BOOLEAN edbol();			/* 0x10daa */
EXTERN VOID edsetmk();			/* 0x10f62 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN VOID EdDisplay();		/* 0x110d2 */
EXTERN VOID EdScroll();			/* 0x1131a */
EXTERN VOID edcursw();			/* 0x11706 */
EXTERN BOOLEAN fsenter();		/* 0x14e22 */
EXTERN VOID fsscan();			/* 0x15072 */
EXTERN VOID Tmouse();			/* 0x17970 */
EXTERN VOID mnuset();			/* 0x23210 */
EXTERN WORD dsknum();			/* 0x24b32 */

EXTERN BYTE dskmenu[];			/* 0x32a08 */
EXTERN WORD fscur;			/* 0x36bee */
EXTERN WORD fsitem;			/* 0x36bf2 */
EXTERN BYTE selblk[];			/* 0x36bf8 */
EXTERN BYTE *fsfilt;			/* 0x36ccc */
EXTERN WORD fsrows;			/* 0x36cd2 */

VOID fsreset()
{
	Tmouse(0, 3);
	mnuset(dskmenu, 0, MA_COUNT, dsknum(selblk));
	DLItem(fsitem + 0, 36, 1);
	edcursw(0);
	fscur = 0;
	fsscan(fsfilt);
	edmark(0);
	if (edlines() <= 0)
		fscur = -1;
	else {
		ednextl();
		edsetmk(4);
		edmark(0);
		edcursw((BYTE) -1);
	}
	if (fsrows == 6)
		DLItem(fsitem + 4, edlines() > 0 ? 24 : 16);
	DLItem(fsitem + 2, 32, 0);
	DLItem(fsitem + 2, 36, max(1, edlines() - fsrows + 1));
	EdScroll(0, 0);
	EdDisplay(0);
}

VOID fsbutn(item)
WORD item;
{
	if (fsenter(item))
		DLItem(item, 21);
}

VOID fspick(n)
WORD n;
{
	if (n != fscur) {
		fscur = n;
		edcursw(0);
		edgoto(fscur + 1);
		edsetmk(4);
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
		DLItem(fsitem + 4, 4);
		if (DLGet(fsitem + 4, 21))
			DLItem(item, 21);
		if (DLGet(fsitem + 4, 20))
			DLItem(item, 20);
	} else {
		edsel(3);
		edcursw(0);
		edmark(0);
		delrgn(1);
		edsel(2);
		copyrgn(4, 3);
		edsel(3);
		edmove(-1);
		eddelc();
		edsetmk(4);
		edmark(0);
		eddelc();
		eddelc();
		edcursw((BYTE) -1);
		EdDisplay((BYTE) -1);
		edsel(2);
	}
}
