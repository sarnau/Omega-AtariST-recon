/*
 * FSDISK.C - the list pane's two popups and the Save As field's hooks,
 * at 0x14b5e..0x14cc4 (358 bytes, four link a6 frames, no tail gap).
 *
 * tnkpane (0x14cc4) adds four dialog items: the path popup (menu 0x32a08,
 * proc fsclimb, item fsitem), the Drive popup (menu 0x32974, proc fsdisk,
 * fsitem+1), the scroll bar (fsitem+2) and the list (fsitem+3).
 *
 *   fsdisk  (0x14b5e)  Drive popup picked: build a block for the drive in a
 *                      local; same drive, nothing; readable, copy it over
 *                      selblk and refresh; else beep and put the popup back.
 *   fsclimb (0x14c04)  path popup picked entry n: climb n-1 directories.
 *   fskey   (0x14c2e)  filesel's dlgrun key handler in Save mode: Save
 *                      (fsitem+4) disabled (24) while the name is empty,
 *                      enabled (16) otherwise.
 *   fsedit  (0x14c82)  the "Save As:" field's proc: run the editor's area
 *                      handler on buffer 3, then return to buffer 2.
 *
 * COINED: fsdisk, fsclimb, edempty, edarea.  EdDisplay 0x110d2 is the
 * binary's own name ("No window in EdDisplay") and fsreset 0x1460c is
 * committed fspane.c's; this file first called them edshow and fsredo.
 * Flags: baseline plus c168 -M -Q.
 */
#include "portab.h"

EXTERN VOID DLItem();			/* 0xd890 -- "DLItem index %d/%d invalid" */
EXTERN WORD edempty();			/* 0x1082c */
EXTERN VOID edsel();			/* 0x10ac2 -- make buffer n current */
EXTERN VOID EdDisplay();			/* 0x110d2 */
EXTERN WORD edarea();			/* 0x11ad2 */
EXTERN VOID fsreset();			/* 0x1460c */
EXTERN VOID Tmouse();			/* 0x17970 -- set the cursor shape */
EXTERN VOID dskpop();			/* 0x246ee */
EXTERN VOID setdrv();			/* 0x2494c */
EXTERN WORD dskok();			/* 0x24aa6 */
EXTERN WORD dskdrv();			/* 0x24b6c */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN VOID memmove_src2dest();		/* 0x30894 */

EXTERN WORD fsitem;			/* 0x36bf2 */
EXTERN BYTE selblk[];			/* 0x36bf8 */

VOID fsdisk(item, drive)
WORD item;
WORD drive;
{
	BYTE	blk[212];

	setdrv(blk, drive - 1);
	if (dskdrv(blk) == dskdrv(selblk)) {
		return;
	}
	Tmouse(0, 3);
	if (dskok(blk)) {
		memmove_src2dest(blk, selblk, 212);
		fsreset();
	} else {
		beep();
		DLItem(item, 36, dskdrv(selblk) + 1);
	}
}

VOID fsclimb(item, n)
WORD item;
WORD n;
{
	while (--n > 0)
		dskpop(selblk);
	fsreset();
}

WORD fskey()
{
	edsel(3);
	EdDisplay(0);
	DLItem(fsitem + 4, edempty() ? 24 : 16);
	edsel(2);
	return (-1);
}

WORD fsedit(item, action, x, y)
LONG item;
WORD action;
WORD x;
WORD y;
{
	WORD	rc;

	edsel(3);
	rc = edarea(item, action, x, y);
	edsel(2);
	return (rc);
}
