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
#include "dialog.h"
#include "dlgpoll.h"
#include "dlgtone.h"
#include "dskdrv.h"
#include "dskok.h"
#include "dskpop.h"
#include "edarea.h"
#include "eddisp.h"
#include "edinsdel.h"
#include "editor.h"
#include "edsel.h"
#include "fsdisk.h"
#include "fsinit.h"
#include "fspane.h"
#include "setdrv.h"
#include "string.h"
#include "tile.h"
#include "tmouse.h"
#include "tnkpane.h"

VOID fsdisk(item, drive)
WORD item;
WORD drive;
{
	BYTE	blk[212];

	setdrv(blk, drive - 1);
	if (dskdrv(blk) == dskdrv(selblk)) {
		return;
	}
	Tmouse(TG_ALWAYS, PTR_BUSY);
	if (dskok(blk)) {
		memmove_src2dest(blk, selblk, sizeof(selblk));
		fsreset();
	} else {
		beep();
		DLItem(item, DA_W, dskdrv(selblk) + 1);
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
	edsel(EB_FIELD);
	EdDisplay(0);
	DLItem(fsitem + FP_ACTION, edempty() ? DC_DISABLED : DS_DISABLED);
	edsel(EB_LIST);
	return (-1);
}

WORD fsedit(item, action, x, y)
LONG item;
WORD action;
WORD x;
WORD y;
{
	WORD	rc;

	edsel(EB_FIELD);
	rc = edarea(item, action, x, y);
	edsel(EB_LIST);
	return (rc);
}
