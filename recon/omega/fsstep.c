/*
 * FSSTEP.C - the file selector's list keys, at 0x14f66..0x15132 (460 bytes).
 *
 * Four functions, each a link a6 frame, no tail gap.  They sit between the
 * selector's list pane (0x144ee..0x14f66: fsadd, fsbutn, fspick, fsopen,
 * tnkpane the builder at 0x14cc4, fsgetnm, fsext) and filesel itself at
 * 0x15132.  The pane is shared by the selector, simset.c's tank catalog and
 * the screen around 0xd9xx; its state is the globals below, its text lives in
 * editor buffer 2, and it is shown through editor window 0.
 *
 *   fsstep (0x14f66)  one step of the selection: dir -1 up, +1 down, 0 open.
 *                     Stepping past the visible rows first moves the scroll
 *                     bar (base item + 2) and scrolls the window one line.
 *                     Answers (BYTE) -1 when it acted, 0 when the selection
 *                     was already at that end.  Nine call sites: three in
 *                     fslist, three in the identical handler at 0xe1b2,
 *                     three inline in case 2 of dlgkey (0x25cb6).
 *   fsdone (0x1505c)  switch editor window 0 off -- tnkpane opened it with
 *                     winset(0, 2, ...).  One call, filesel's last (0x15400).
 *   fsscan (0x15072)  refill the list from the selector's disk block through
 *                     dirscan, recording the extension filter.  Called from
 *                     the pane refresh at 0x14676 and from 0x13652.
 *   fslist (0x150c8)  filesel's dialog key handler (dlgadd at 0x15174).  264
 *                     and 260 are the keypad north and south codes (posset.c's
 *                     gridval); Return opens only while curpane() is 0.
 *
 * NAMES.  fsdone, fslist, winset, delrgn, edsel, edmark are filesel.c's and
 * selblk is savechg.c's.  EdScroll is the binary's own ("No window in
 * EdScroll" at 0x3242c, pushed at 0x11326).  COINED HERE: fsstep, fsscan,
 * edlines, fsadd, fspick, fsopen, fscur, fstop, fsitem, fsfilt, fsrows.
 * (0x10fc6 names itself "PtoM" in "Invalid mark %d for PtoM", 0x323e0, but
 * filesel.c's edmark is kept so the tree has one name per address.)
 *
 * Flags: the baseline plus c168 -@relvh -W -1, and as68 without -k.
 * -@relvh evaluates the call first in `fscur < edlines() - 1', moving its
 * result to d1 instead of pushing a pre-loaded fscur.  -W widens the (BYTE) -1
 * arm of fslist's ?:, and -1 keeps fsstep's own char return a bare move.b.
 * -k would leave a nop for the ?:'s zero-length bra.  (-@relvh -N without -W
 * -1 builds identically; -W -1 is chosen because filesel.c needs -W.)
 *
 * Built together with filesel.c (0x15132) and savechg.c (0x154d0) under one
 * command line -- c068 -c, c168 baseline -@relvh -W -Q -1, as68 without -k --
 * all three stay byte-identical, and the 1386-byte concatenation of this file
 * and filesel.c verifies clean at 0x14f66: no flag conflict with the files
 * above.  Weak evidence only.
 */
#include "portab.h"

EXTERN VOID DLItem();			/* 0xd890 -- "DLItem index %d/%d invalid" */
EXTERN VOID winset();			/* 0xfef6 -- "Invalid window %d"; -1 = off */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN WORD edlines();			/* 0x10816 -- lines in the current buffer */
EXTERN VOID edsel();			/* 0x10ac2 -- make buffer n current */
EXTERN VOID edmark();			/* 0x10fc6 -- "Invalid mark %d for PtoM" */
EXTERN VOID EdScroll();			/* 0x1131a -- "No window in EdScroll" */
EXTERN VOID fsadd();			/* 0x1458c -- dirscan's callback, one line */
EXTERN VOID fspick();			/* 0x14786 -- select line n */
EXTERN VOID fsopen();			/* 0x147f0 -- open the selected line */
EXTERN WORD curpane();			/* 0x1d92e */
EXTERN VOID dirscan();			/* 0x249b2 */

EXTERN WORD fscur;			/* 0x36bee -- selected line */
EXTERN WORD fstop;			/* 0x36bf0 -- first line shown */
EXTERN WORD fsitem;			/* 0x36bf2 -- the pane's base dialog item */
EXTERN BYTE selblk[];			/* 0x36bf8 -- the selector's disk block */
EXTERN BYTE *fsfilt;			/* 0x36ccc -- extension filter, 0L for all */
EXTERN WORD fsrows;			/* 0x36cd2 -- rows visible */

WORD fsstep(item, dir)
WORD item;
WORD dir;
{
	if (dir < 0 && fscur > 0) {
		if (fscur <= fstop) {
			DLItem(fsitem + 2, 32, fstop - 1);
			EdScroll(-1);
		}
		fspick(fscur - 1);
	} else if (dir > 0 && fscur < edlines() - 1) {
		if (fscur >= fstop + fsrows - 1) {
			DLItem(fsitem + 2, 32, fstop + 1);
			EdScroll(1);
		}
		fspick(fscur + 1);
	} else if (!dir)
		fsopen(item);
	else
		return (0);
	return ((BYTE) -1);
}

VOID fsdone()
{
	winset(0, -1);
}

VOID fsscan(ext)
BYTE *ext;
{
	fsfilt = ext;
	edsel(2);
	edmark(0);
	delrgn(1);
	dirscan(selblk, ext, fsadd);
	edmark(0);
}

WORD fslist(item, key)
WORD item;
WORD key;
{
	return (key == 264 && fsstep(item, -1) || key == 260 && fsstep(item, 1)
	    || key == 13 && curpane() == 0 && fsstep(item, 0) ? (BYTE) -1 : 0);
}
