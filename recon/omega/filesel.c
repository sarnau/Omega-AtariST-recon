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
#include "coords.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "edinsdel.h"
#include "editor.h"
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
#include "tile.h"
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
	Tdraw(AT_MID(0), AT_MID(0), TG_IOBOX, mode ? IO_BOX : IO_SAVEBOX);
	dlgnew();
	dlgadd(DI_PROC, tnkinfo,
	       DI_KEY, fslist, DA_END);
	tnkpane(AT_MID(-18), AT_MID(-52), AT_MID(-18), AT_MID(24),
		AT_MID(-4), AT_MID(12), mode ? AT_MID(-9) : AT_MID(-10),
		AT_MID(-48), mode ? 6 : 3, FL_PANE);
	drvmenu.mn_item = fsdrvs;
	DLItem(FL_PANE + FP_DRIVE, DA_MINW, FL_DRIVEW);
	dlgadd(DI_BUTTON, AT_MID(6), AT_MID(28),
	       mode ? (mode == 2 ? "Delete" : "Open") : "Save",
	       DA_IMG, IMG_SHORT, DA_COLOR, INK_LABEL, DA_KEY, DK_RETURN,
	       DA_CALL, fsbutn,
	       DI_BUTTON, AT_MID(-4), AT_MID(28), "Cancel", DA_IMG, IMG_SHORT,
	       DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, DK_ESC, DA_END);
	if (!mode) {
		edfmt(EF_NAME, EDLEN_NAME);
		dlgadd(DI_PROC, fsedit, DA_POS, AT_MID(13), AT_MID(-48),
		       DA_H, FL_NAMEH, DA_W, FL_NAMEW, DA_END);
		pnltitl(AT_MID(5), AT_MID(-52), 60, "Save As:");
		Tdraw(AT_MID(13), AT_MID(-52), TG_ALWAYS, AL_FIELD);
	}
	fsext(ext);
	dlgdraw(0);
	scrflip();
	if (!mode) {
		edsel(EB_FIELD);
		edmark(MK_START);
		delrgn(MK_END);
		winset(WIN_LINE, EB_FIELD, AT_MID(13), AT_MID(-48), 1, 14);
		edsel(EB_LIST);
		abtwait();
	}
	if ((item = dlgrun(0L, mode ? 0L : fskey)) != FL_CANCEL) {
		if (!mode) {
			edsel(EB_FIELD);
			edmark(MK_START);
		}
		fsgetnm(name);
	} else
		*name = 0;
	if (!mode)
		winset(WIN_LINE, EB_NONE);
	fsdone();
	Tmouse(TG_ALWAYS, PTR_BUSY);
	return (item != FL_CANCEL);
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
	if (filesel(ext, buf, 2) && fileact(DISK_USER, buf, FA_DELETE, 0L,
	    (BYTE) -1) && name)
		strcpy(name, buf);
}

BOOLEAN selsave(ext, name)
BYTE *ext;
BYTE *name;
{
	abtwait();
	return (filesel(ext, name, 0));
}
