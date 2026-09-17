/*
 * TNKPANE.C - the scrolling list pane's builder and accessors, at
 * 0x14cc4..0x14f66 (674 bytes, six link a6 frames, no tail gap).
 *
 *   tnkpane (0x14cc4)  build the pane: path popup, drive popup, scroll bar,
 *                      list region; editor buffer 2 in window 0.  It is the
 *                      LIST PANE (filesel.c is right); in simset.c it is the
 *                      "Tank Files"/"Battlefields" file list, not a readout.
 *   fsenter (0x14e22)  if the current line is a folder (glyph 26), enter it.
 *   fsgetnm (0x14e8a)  the selected line as a full pathname, filter appended.
 *   fsext   (0x14f0c)  set the extension filter, rescanning on a change.
 *                      lsttitl.c calls this address as `setext'.
 *   setdirs (0x14f3e)  whether fsadd lists directories.
 *   edcurs  (0x14f4e)  simclik.c's name; a forwarder to 0x11706.
 *
 * TWO FIXES TO COMMITTED FILES came out of this one.  lsttitl.c called
 * 0x14f0c as setext, a name nothing defines -- the link was broken, and the
 * name check could not see it because lsttitl.c carried no address
 * comments; it now calls fsext.  simset.c described tnkpane as "the tank
 * readout at the right"; it is this list pane, which simset places on the
 * right for its file lists.
 *
 * NAMES.  tnkpane, fsgetnm and fsext are the committed callers'; edcurs is
 * simclik.c's.  fsenter, setdirs and the pane globals fsx, fsy, fsdirs,
 * drvmenu and drvnams are COINED.  Callees follow committed spellings:
 * fsreset, fsdisk, fsclimb, edblink and dskmenu -- this agent had coined
 * fsrfsh, drvpick, fsuplvl, edwflag and dirmenu for the same addresses.
 * committed fspane.c had used edcurs for 0x11706, the routine the edcurs
 * forwarder calls; that is edcursw now, and edcurs keeps its address.
 *
 * BYTE-IDENTICAL: 674 bytes, 0 masked and 0 strong mismatches.  The module
 * and five of its six functions match once in the text; edcurs alone would
 * also match Tfree and need a pin.  No literals of its own.
 *
 * Flags: baseline plus c168 -V (buf + 2 is a lea, move.l and addq.l).
 */
#include "portab.h"

#include "coords.h"
#include "dialog.h"
#include "editor.h"
#include "filesel.h"
/*
 * edchar() returns a BYTE, but the calls here were compiled against
 * a WORD declaration; EDCHAR_WORD keeps edinsdel.h from declaring it BYTE.
 */
#define EDCHAR_WORD
EXTERN WORD edchar();			/* 0x10842 */

#include "catclik.h"
#include "dirpath.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "dskadd.h"
#include "dskdrv.h"
#include "edinsdel.h"
#include "editscr.h"
#include "edsel.h"
#include "edshow.h"
#include "fileio.h"
#include "fsdisk.h"
#include "fsinit.h"
#include "fspane.h"
#include "menu.h"
#include "mnuproc.h"
#include "string.h"
#include "tmlist.h"
#include "tnkpane.h"

VOID tnkpane(py, px, dy, dx, sy, sx, ly, lx, rows, item)
WORD py;
WORD px;
WORD dy;
WORD dx;
WORD sy;
WORD sx;
WORD ly;
WORD lx;
WORD rows;
WORD item;
{
	fsrows = rows;
	fsy = ly;
	fsx = lx;
	fsitem = item;
	drvmenu.mn_item = drvnams;
	dlgadd(DI_PROC, mnuproc, DA_VAR, &dskmenu, DA_POS, py, px,
	       DA_CALL, fsclimb, DA_MINW, FP_PATHW,
	       DI_PROC, mnuproc, DA_VAR, &drvmenu, DA_POS, dy, dx,
	       DA_CALL, fsdisk, DA_MINW, FP_DRIVEW,
	       DI_PROC, tmlist, DA_POS, sy, sx, DA_H, FP_BARLEN,
	       DA_VAR, &fstop, DA_CALL, fsscrl,
	       DI_AREA, ly, lx, rows * CHR, FP_FILESW,
	       DA_CALL, catclik, DA_END);
	edsel(EB_LIST);
	winset(WIN_PANE, EB_LIST, ly, lx, fsrows, 14);
	edblink(0);
	DLItem(fsitem + FP_DRIVE, DA_W, dskdrv(selblk) + 1);
	fsfilt = 0L;
}

WORD fsenter(item)
WORD item;
{
	BYTE	buf[82];

	if ((fsrows == 6 || item == FL_FILES || item == FL_KEYS)
	    && (BYTE) edchar() == 26) {
		edcopy(buf, 79);
		dskadd(selblk, buf + 2);
		fsreset();
		return (0);
	}
	return ((BYTE) -1);
}

VOID fsgetnm(name)
BYTE *name;
{
	BYTE	buf[82];

	edcopy(buf, 79);
	if (buf[0] <= 32 || buf[0] > 126)
		memmove_src2dest(buf + 2, buf, 13);
	dirpath(selblk, buf, name);
	if (fsfilt)
		addext(name, fsfilt, 0);
}

VOID fsext(ext)
BYTE *ext;
{
	if (!fsfilt || !stricmp(ext, fsfilt)) {
		fsfilt = ext;
		fsreset();
	}
}

VOID setdirs(flag)
BYTE flag;
{
	fsdirs = flag;
}

VOID edcurs(flag)
BYTE flag;
{
	edcursw(flag);
}
