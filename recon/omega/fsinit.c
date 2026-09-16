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

typedef struct {
	LONG	mi_text;
	WORD	mi_val;
	BYTE	mi_key;
	BYTE	mi_flag;
} MITEM;

/* A menu descriptor, twenty bytes (mnuadd.c). */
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
} MENU;

EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID logdraw();			/* 0x13136 -- draw the login screen, build its dialog */
EXTERN VOID dlgmsg();			/* 0x12ee6 */
EXTERN VOID btnbar();			/* 0x12fec -- load a button-bar preset into items 1..3 */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN BOOLEAN chkpass();		/* 0x13e84 */
EXTERN WORD idinfo();			/* 0x14092 -- a BYTE function; see above */
EXTERN VOID dskcurr();			/* 0x24928 */
EXTERN WORD drive_is_available();	/* 0x2e660 */
EXTERN WORD edlines();			/* 0x10816 */
EXTERN VOID EdScroll();			/* 0x1131a */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID strcat();			/* 0x2fcc8 */
EXTERN BYTE *strchr();			/* 0x2fd8a */
EXTERN VOID edins();			/* 0x10336 -- insert a line in sorted order */

EXTERN BYTE dsgpath[];			/* 0x312f0 */
EXTERN WORD nbattle;			/* 0x390dc */

/*
 * The bss run 0x36bee..0x36cd4, laid out here by c068 -G in the image's
 * order: the file selector's pane state and its disk block.  Its users run
 * from login.c (just before this file) to savechg.c; the others keep
 * EXTERNs.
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
EXTERN BYTE drvltr[][4];		/* 0x32a4c, defined below */
EXTERN BYTE drvtxt[][10];		/* 0x32a64, defined below */
EXTERN MITEM drvnams[];			/* 0x329d8, defined below */
EXTERN MITEM dskitms[];			/* 0x32988, defined below */

MENU drvmenu = { 0L, drvnams, 8000, 8000, 6, 0x12, 36 };	/* 0x32974 */

MITEM dskitms[] = {			/* 0x32988 */
	{ selblk + 81 }, { selblk + 94 }, { selblk + 107 }, { selblk + 120 },
	{ selblk + 133 }, { selblk + 146 }, { selblk + 159 }, { selblk + 172 },
	{ selblk + 185 }, { selblk + 198 }
};

MITEM drvnams[] = {			/* 0x329d8 */
	{ drvtxt[0] }, { drvtxt[1] }, { drvtxt[2] },
	{ drvtxt[3] }, { drvtxt[4] }, { drvtxt[5] }
};

MENU dskmenu = { 0L, dskitms, 8000, 8000, 10, 0x12, 36 };	/* 0x32a08 */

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
	if (n == 2)
		n = fsrows - 1;
	else if (n == -2)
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
