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

EXTERN VOID getname();			/* 0x2ef2e -- base name of a path */
EXTERN VOID scrcopy();			/* 0x29e16 -- shown page to the other */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID pnltitl();			/* 0x2389e -- framed panel with a caption */
EXTERN VOID dlgnew();			/* 0xd1c2 -- start a fresh item list */
EXTERN VOID dlgadd();			/* 0xd1ea -- "To many dialog items" */
EXTERN WORD dlgrun();			/* 0xd530 -- one pass of the dialog loop */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID tnkinfo();			/* 0x1d93a */

EXTERN VOID setdrv();			/* 0x2494c */
EXTERN VOID dskcurr();			/* 0x24928 */
EXTERN VOID dirpath();			/* 0x24b40 */
EXTERN VOID dskadd();			/* 0x24750 */
EXTERN VOID dskpop();			/* 0x246ee */
EXTERN VOID vidinit();			/* 0x28f96 */
EXTERN VOID sndinit();			/* 0x15cd2 */
EXTERN VOID mouinit();			/* 0x2b796 */
EXTERN VOID timinit();			/* 0x2b078 */
EXTERN VOID kbd_init();			/* 0x2bc7c */
EXTERN VOID rndinit();			/* 0x15956 */
EXTERN VOID txtcolr();			/* 0x15a40 */
EXTERN VOID kbd_term();			/* 0x2bc84 */
EXTERN VOID rndterm();			/* 0x1596a */
EXTERN VOID timterm();			/* 0x2b08c */
EXTERN VOID mouexit();			/* 0x2b7ac */
EXTERN VOID sndterm();			/* 0x15d1a */
EXTERN VOID scrquit();			/* 0x290ae */

EXTERN BYTE selblk[];			/* 0x36bf8 -- the file selector's disk block */

WORD savechg(path)
BYTE *path;
{
	WORD	item;
	BYTE	name[80];

	getname(path, name);
	scrcopy();
	setshow((BYTE) -1);
	Tdraw(12000, 12000, 0, 40);
	pnltitl(11991, 11956, 56, "Save changes");
	pnltitl(11997, 11956, 56, "to");
	pnltitl(12003, 11956, 56, "%s?", name);
	dlgnew();
	dlgadd(8, tnkinfo,
	       1, 12008, 12020, "Cancel", 37, 42, 38, 209, 21, 32, 35,
	       1, 11988, 12020, "Yes", 37, 42, 38, 209, 21, 32, 121, 33, 64,
	       1, 11998, 12020, "No", 37, 42, 38, 209, 21, 32, 110,
	       0);
	item = dlgrun(0L, 0L);
	scrflip();
	return (item - 1);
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
	txtcolr(-1);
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
