/*
 * FILESEL.C - the file selector, at 0x15132..0x154d0 (926 bytes).
 *
 * filesel(ext, name, mode) 0x15132 builds and runs the selector dialog;
 * mode -1 is Open, 2 is Delete, 0 is Save (adds the "Save As:" edit field).
 * selopen 0x15428 (mode -1), delfile 0x1544a (mode 2, then fileact 2 on the
 * pick) and selsave 0x154ae (abtwait, mode 0) are its wrappers.
 *
 * .data is the 38 bytes at 0x32aa8: "Delete" "Open" "Save" "Cancel"
 * "Save As:", between the drive table's "  " (0x32aa4) and the save-changes
 * query's "Save changes" (0x32ace).
 *
 * Flags: baseline plus c168 -W -Q and c068 -c (the BYTE local at -1).
 * Callee names other than the committed ones are COINED.
 */
#include "portab.h"
#include "curpane.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "edinsdel.h"
#include "editscr.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "fileact.h"
#include "filesel.h"
#include "fsdisk.h"
#include "fsinit.h"
#include "fspane.h"
#include "fsstep.h"
#include "kbwait.h"
#include "menu.h"
#include "pnltitl.h"
#include "scrcopy.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "string.h"
#include "tdraw.h"
#include "tmouse.h"
#include "tnkpane.h"

BOOLEAN filesel(ext, name, mode)
BYTE *ext;
BYTE *name;
BYTE mode;
{
	BYTE	item;

	scrcopy();
	setshow(0);
	Tdraw(12000, 12000, 5, mode ? 0 : 1);
	dlgnew();
	dlgadd(8, tnkinfo, 7, fslist, 0);
	tnkpane(11982, 11948, 11982, 12024, 11996, 12012, mode ? 11991 : 11990,
		11952, mode ? 6 : 3, 2);
	drvmenu.mn_item = fsdrvs;
	DLItem(3, 42, 8);
	dlgadd(1, 12006, 12028, mode ? (mode == 2 ? "Delete" : "Open") : "Save",
	       37, 42, 38, 209, 32, 64, 34, fsbutn,
	       1, 11996, 12028, "Cancel", 37, 42, 38, 209, 21, 32, 35, 0);
	if (!mode) {
		edfmt((BYTE) -1, 8);
		dlgadd(8, fsedit, 40, 12013, 11952, 42, 4, 36, 58, 0);
		pnltitl(12005, 11948, 60, "Save As:");
		Tdraw(12013, 11948, 0, 47);
	}
	fsext(ext);
	dlgdraw(0);
	scrflip();
	if (!mode) {
		edsel(3);
		edmark(0);
		delrgn(1);
		winset(1, 3, 12013, 11952, 1, 14);
		edsel(2);
		abtwait();
	}
	if ((item = dlgrun(0L, mode ? 0L : fskey)) != 7) {
		if (!mode) {
			edsel(3);
			edmark(0);
		}
		fsgetnm(name);
	} else
		*name = 0;
	if (!mode)
		winset(1, -1);
	fsdone();
	Tmouse(0, 3);
	return (item != 7);
}

BOOLEAN selopen(ext, name)
BYTE *ext;
BYTE *name;
{
	return (filesel(ext, name, (BYTE) -1));
}

VOID delfile(ext, name)
BYTE *ext;
BYTE *name;
{
	BYTE	buf[80];

	if (name)
		*name = 0;
	if (filesel(ext, buf, 2) && fileact(2, buf, 3, 0L, (BYTE) -1) && name)
		strcpy(name, buf);
}

BOOLEAN selsave(ext, name)
BYTE *ext;
BYTE *name;
{
	abtwait();
	return (filesel(ext, name, 0));
}
