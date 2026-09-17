/*
 * FSINIT.C - the list pane's start-up, scrolling and line adding, at
 * 0x144a2..0x1460c.
 *
 * Four link a6 frames and no tail gap, 362 bytes, and 308 bytes of .data at
 * 0x32974..0x32aa8: the pane's menus and drive labels, then the folder
 * glyph "\032\033" and the indent "  ", directly before committed
 * filesel.c's data.
 *
 *   0x144a2  fsinit  68  at start-up: list directories, find the current
 *                        drive, grey out drive B in both menus if absent
 *   0x144e6  fsterm   8  empty, at shutdown
 *   0x144ee  fsscrl 158  scroll the pane n lines, +-2 a page, clamped
 *   0x1458c  fsadd  128  dirscan's callback: one line, sorted into place
 *
 * fsadd prefixes a directory with the folder glyph and a file with two
 * spaces, cuts the extension off when a filter is set, and inserts the line
 * in sorted order.  The pane's initialised tables sit in .data between
 * login.c's literals and these two strings, at 0x32974..0x32aa0.  The
 * drive labels are the arrays drvltr/drvtxt, not literals: literals would
 * be pooled in the tables' order, with "Drive A:" first.  The tables need
 * c168 to fold selblk + 81 and drvtxt[1] into one relocatable long in an
 * initialiser, which it declines under -p.
 *
 * NAMES.  fsinit, fsterm, dskitms, drvltr and drvtxt are COINED; drvmenu
 * and drvnams are tnkpane.c's, dskmenu fspane.c's, fsdrvs filesel.c's;
 * fsmenu (0x32978) is drvmenu.mn_item, which tnkpane.c and filesel.c name
 * as a variable of its own and nothing defines.  fsscrl is committed
 * catclik.c's and tnkpane.c's; fsadd is committed fsstep.c's.  fsterm
 * alone matches 19 empty stubs in the text and would need a pin if split;
 * the module does not.
 *
 * BYTE-IDENTICAL: 362 bytes of text, 0 masked and 0 strong mismatches.
 * The 308 bytes of data match the image (checked with a build without -p,
 * whose text differs).
 *
 * FLAGS: the base plus -@relvh (fsscrl evaluates edlines() first), -M (the
 * tst.w after fstop + n), -9 and the new -@fold1, and as68 -c.
 * NEW FLAG -@fold1: under -9, fsinit's `fsdrvs[1].mi_flag = 1' folds the
 * array index 8 into the static's address but not the member offset 7 --
 * lea 8+_fsdrvs,a0 / move.b #1,7(a0).  Stock c168 folds both or neither.
 * Forced onto every module it changes batlset, tnkmove and usefuel, three of
 * the five -9 users, so it is strictly per-module; off, it changes nothing.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "drvavail.h"
#include "dsgscr.h"
#include "dskcurr.h"
#include "eddisp.h"
#include "edinsdel.h"
#include "fsinit.h"
#include "idinfo.h"
#include "logdlg.h"
#include "menu.h"
#include "retscan.h"
#include "slider.h"
#include "string.h"
#include "tload.h"
#include "tsave.h"

/*
 * The bss run 0x36bee..0x36cd4, laid out here by c068 -G in the image's
 * order: the file selector's pane state and its disk block.  Its users run
 * from login.c (just before this file) to savechg.c; the others read
 * it through fsinit.h.
 */
WORD fscur;			/* 0x36bee */
WORD fstop;			/* 0x36bf0 */
WORD fsitem;			/* 0x36bf2 */
WORD fsx;			/* 0x36bf4 */
WORD fsy;			/* 0x36bf6 */
BYTE selblk[212];		/* 0x36bf8 */
BYTE *fsfilt;			/* 0x36ccc */
BYTE fsdirs;			/* 0x36cd0 */
WORD fsrows;			/* 0x36cd2 */

/*
 * The list pane's menus, 0x32974..0x32aa0.  drvmenu is the Drive popup;
 * its item list (the word other files call fsmenu, 0x32978) is drvnams
 * here and fsdrvs in the Save dialog.  dskmenu is the path popup, its items
 * the ten directory names in selblk.  The drive labels are two string
 * arrays after the tables: the image has "A:".."F:" before "Drive A:" even
 * though the tables that use them stand the other way round.
 */
MENU drvmenu = { 0L, drvnams, AT(0), AT(0), 6, MN_CENTRED | MN_TALL, 36 };	/* 0x32974 */

MITEM dskitms[] = {			/* 0x32988 */
	{ selblk + 81 }, { selblk + 94 }, { selblk + 107 }, { selblk + 120 },
	{ selblk + 133 }, { selblk + 146 }, { selblk + 159 }, { selblk + 172 },
	{ selblk + 185 }, { selblk + 198 }
};

MITEM drvnams[] = {			/* 0x329d8 */
	{ drvtxt[0] }, { drvtxt[1] }, { drvtxt[2] },
	{ drvtxt[3] }, { drvtxt[4] }, { drvtxt[5] }
};

MENU dskmenu = { 0L, dskitms, AT(0), AT(0), 10, MN_CENTRED | MN_TALL, 36 };	/* 0x32a08 */

MITEM fsdrvs[] = {			/* 0x32a1c */
	{ drvltr[0] }, { drvltr[1] }, { drvltr[2] },
	{ drvltr[3] }, { drvltr[4] }, { drvltr[5] }
};

BYTE drvltr[][4] = { "A:", "B:", "C:", "D:", "E:", "F:" };	/* 0x32a4c */
BYTE drvtxt[][10] = {			/* 0x32a64 */
	"Drive A:", "Drive B:", "Drive C:", "Drive D:", "Drive E:", "Drive F:"
};

VOID fsinit()
{
	fsdirs = -1;
	dskcurr(selblk);
	if (!drive_is_available(1)) {
		fsdrvs[1].mi_flag = 1;
		drvnams[1].mi_flag = 1;
	}
}

VOID fsterm()
{
}

VOID fsscrl(item, n)
WORD item;
WORD n;
{
	if (n == SL_PAGEFWD)
		n = fsrows - 1;
	else if (n == SL_PAGEBACK)
		n = 1 - fsrows;
	if (fstop + n > edlines() - fsrows)
		n = edlines() - fsrows - fstop;
	else if (fstop + n < 0)
		n = -fstop;
	fstop += n;
	EdScroll(n, fstop);
}

VOID fsadd(name, isdir)
BYTE *name;
BYTE isdir;
{
	BYTE	line[82];

	if (!isdir || fsdirs) {
		if (isdir)
			strcpy(line, "\032\033");
		else
			strcpy(line, "  ");
		strcat(line, name);
		if (!isdir && fsfilt)
			*strchr(line, '.') = 0;
		edins(line);
	}
}
