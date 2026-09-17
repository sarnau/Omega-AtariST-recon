/*
 * SAVECHG.C - the "Save changes?" query, the selector's drive and directory
 * helpers, and the program's start-up and shutdown, at 0x154d0..0x15732.
 *
 * Six link a6 frames and no tail gap, 610 bytes, and 38 bytes of .data at
 * 0x32ace:
 *
 *   0x154d0  savechg  358  "Save changes to <name>?" -- 0 Cancel, 1 Yes, 2 No
 *   0x15636  seldrv    52  the selector's current drive, or a chosen one
 *   0x1566a  fldpath   32  a path in the selector's directory
 *   0x1568a  seldir    48  push or pop a directory on the selector
 *   0x156ba  sysinit   76  bring every subsystem up
 *   0x15706  systerm   44  take every subsystem down, ending in scrquit
 *
 * savechg's buttons are Cancel on '#', Yes on 'y' and the default, and No
 * on 'n', and it returns dlgrun() - 1; its caller at 0x2c93e switches on
 * that.  sysinit's only caller is 0x2c542, which committed vidinit.c calls
 * the game's init; systerm is called from Error and from 0x2c80e.
 *
 * NAMES.  All COINED except fldpath, which committed posset.c already
 * spells -- the bytes confirm its reading as a plain dirpath on the
 * selector block, though of its seven callers only one is posset's, so
 * nothing here is specific to battlefields.  txtcolr 0x15a40 is committed
 * txtprnt.c's.  sndinit 0x15cd2 is committed prntat.c's.  sndterm 0x15d1a, rndinit 0x15956, rndterm 0x1596a, mouinit
 * 0x2b796 and selblk 0x36bf8 are PROVISIONAL.  This agent's first
 * spellings kbd_ini and kbd_ter truncated onto committed kbd.c's kbd_init
 * and kbd_term; the name check caught it.  Its fontset for 0x15a40
 * follows txtprnt.c, which defines the function.
 *
 * DATA.  The 38 bytes land once in the image, at 0x32ace: after the file
 * selector's "Save As:" and before "vka", which belongs to the formatter at
 * 0x15b70.  So this file's literals sit exactly between those two files'.
 *
 * BYTE-IDENTICAL: 610 bytes of text, 0 masked and 0 strong mismatches, and
 * 38 bytes of data identical to the image.  Each function's masked
 * skeleton, and the module's, occurs once in the text.
 *
 * FLAGS: the base plus -W, the ext.w on (BYTE) -1, as in prnask.c.
 */
#include "portab.h"
#include "coords.h"
#include "curpane.h"
#include "dialog.h"
#include "dirpath.h"
#include "dlglist.h"
#include "dskadd.h"
#include "dskcurr.h"
#include "dskpop.h"
#include "fsinit.h"
#include "kbd.h"
#include "mouhide.h"
#include "mouinit.h"
#include "path.h"
#include "pnltitl.h"
#include "prntat.h"
#include "rand.h"
#include "savechg.h"
#include "scrcopy.h"
#include "scrdiss.h"
#include "screxit.h"
#include "scrflip.h"
#include "setdrv.h"
#include "sndidle.h"
#include "tdraw.h"
#include "tile.h"
#include "timer.h"
#include "txtprnt.h"
#include "vidinit.h"

WORD savechg(path)
BYTE *path;
{
	WORD	item;
	BYTE	name[80];

	getname(path, name);
	scrcopy();
	setshow((BYTE) -1);
	Tdraw(AT_MID(0), AT_MID(0), TG_ALWAYS, AL_BOX);
	pnltitl(AT_MID(-9), AT_MID(-44), 56, "Save changes");
	pnltitl(AT_MID(-3), AT_MID(-44), 56, "to");
	pnltitl(AT_MID(3), AT_MID(-44), 56, "%s?", name);
	dlgnew();
	dlgadd(DI_PROC, tnkinfo,
	       DI_BUTTON, AT_MID(8), AT_MID(20), "Cancel", DA_IMG, IMG_SHORT,
	       DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, DK_ESC,
	       DI_BUTTON, AT_MID(-12), AT_MID(20), "Yes", DA_IMG, IMG_SHORT,
	       DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, 'y', DA_KEY2, DK_RETURN,
	       DI_BUTTON, AT_MID(-2), AT_MID(20), "No", DA_IMG, IMG_SHORT,
	       DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, 'n', DA_END);
	item = dlgrun(0L, 0L);
	scrflip();
	return (item - SC_CANCEL);
}

VOID seldrv(drive)
WORD drive;
{
	if (drive)
		setdrv(selblk, drive - 1);
	else
		dskcurr(selblk);
}

VOID fldpath(name, dest)
BYTE *name;
BYTE *dest;
{
	dirpath(selblk, name, dest);
}

VOID seldir(name)
BYTE *name;
{
	if (name)
		dskadd(selblk, name);
	else
		dskpop(selblk);
}

VOID sysinit(argc, argv)
WORD argc;
BYTE **argv;
{
	vidinit(argc, argv);
	sndinit();
	mouinit(argc, argv);
	timinit();
	kbd_init();
	rndinit();
	txtcolr(TX_NORMAL);
}

VOID systerm()
{
	kbd_term();
	rndterm();
	timterm();
	mouexit();
	sndterm();
	scrquit();
}
