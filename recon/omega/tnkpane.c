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

typedef struct {
	LONG	mi_text;
	WORD	mi_val;
	BYTE	mi_key;
	BYTE	mi_flag;
} MITEM;			/* a menu item, eight bytes (fsinit.c) */

typedef struct {
	LONG	mn_text;		/* 0  the title */
	MITEM	*mn_item;		/* 4 */
	WORD	mn_ypos;		/* 8 */
	WORD	mn_xpos;		/* 10 */
	BYTE	mn_nitem;		/* 12 */
	BYTE	mn_flag;		/* 13 */
	WORD	mn_ncol;		/* 14 */
	WORD	mn_high;		/* 16 */
	WORD	mn_pad;			/* 18 */
} MENU;				/* a menu descriptor, twenty bytes (fsinit.c) */

EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID winset();			/* 0xfef6 */
EXTERN WORD edchar();			/* 0x10842 */
EXTERN VOID edcopy();			/* 0x10852 */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN VOID edblink();			/* 0x11670 */
EXTERN VOID edcursw();			/* 0x11706 */
EXTERN VOID fsscrl();			/* 0x144ee */
EXTERN VOID fsreset();			/* 0x1460c */
EXTERN VOID catclik();			/* 0x1493e */
EXTERN VOID fsdisk();			/* 0x14b5e */
EXTERN VOID fsclimb();			/* 0x14c04 */
EXTERN VOID dskadd();			/* 0x24750 */
EXTERN VOID dirpath();			/* 0x24b40 */
EXTERN WORD dskdrv();			/* 0x24b6c */
EXTERN VOID mnuproc();			/* 0x270ac */
EXTERN VOID tmlist();			/* 0x27e00 */
EXTERN BOOLEAN stricmp();		/* 0x2f526 */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN VOID memmove_src2dest();		/* 0x30894 */

EXTERN MENU drvmenu;			/* 0x32974 -- fsinit.c */
EXTERN MITEM drvnams[];			/* 0x329d8 -- fsinit.c */
EXTERN BYTE dskmenu[];			/* 0x32a08 */
EXTERN WORD fstop;			/* 0x36bf0 */
EXTERN WORD fsitem;			/* 0x36bf2 */
EXTERN WORD fsx;			/* 0x36bf4 */
EXTERN WORD fsy;			/* 0x36bf6 */
EXTERN BYTE selblk[];			/* 0x36bf8 */
EXTERN BYTE *fsfilt;			/* 0x36ccc */
EXTERN BYTE fsdirs;			/* 0x36cd0 */
EXTERN WORD fsrows;			/* 0x36cd2 */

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
	dlgadd(8, mnuproc, 35, dskmenu, 40, py, px, 34, fsclimb, 42, 16,
	       8, mnuproc, 35, &drvmenu, 40, dy, dx, 34, fsdisk, 42, 10,
	       8, tmlist, 40, sy, sx, 42, 11, 35, &fstop, 34, fsscrl,
	       5, ly, lx, rows * 4, 60, 34, catclik, 0);
	edsel(2);
	winset(0, 2, ly, lx, fsrows, 14);
	edblink(0);
	DLItem(fsitem + 1, 36, dskdrv(selblk) + 1);
	fsfilt = 0L;
}

WORD fsenter(item)
WORD item;
{
	BYTE	buf[82];

	if ((fsrows == 6 || item == 5 || item == 1) && (BYTE) edchar() == 26) {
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
