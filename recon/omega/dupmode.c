/*
 * DUPMODE.C - the disk Duplicator's buttons, messages and mode switch, at
 * 0x0d9f6..0x0dde4 (1006 bytes), and 242 bytes of .data at 0x320e6: the
 * extension table dupexts, then this range's literals.
 *
 *   0x0d9f6  rdcopy   44  fileact() procedure: read a file into mempool
 *   0x0da22  wrcopy   44  fileact() procedure: write it back out
 *   0x0da4e  catbtn   88  a category radio button
 *   0x0daa6  dupmenu  70  the Duplicator's menu bar
 *   0x0daec  dupsel  112  the Select button: toggle a line's 127 mark
 *   0x0db5c  dupmsg  116  three lines in the message box
 *   0x0dbd0  dupmode 338  switch between choosing source files and the dest.
 *   0x0dd22  dupclr  158  Clear (source) / Cancel (dest)
 *   0x0ddc0  dupwait  36  "...COPYING..." / "PLEASE WAIT"
 *
 * THE DUPLICATOR IS PROBABLY ONE FILE, 0x0d9f6..0x0e55e, registered as
 * three because three agents built it: this one, dupgo.c above and
 * dupscr.c.  The data runs dupexts, then these literals, then dupgo's,
 * then dupscr's, with no break -- which one file would produce, but so
 * would three.  No flag conflict was tested across them.
 *
 * NAMES.  rdcopy and wrcopy are committed imprint.c's.  Everything else is
 * COINED, and reconciled across the three modules when they landed: each
 * function keeps the name its defining module gave it (0xdbd0 is dupmode,
 * not setphase; 0xe142 is dupidle, not a second dupsel), and the bss names
 * are dupdest 0x36a8c (0 = choosing sources, 1 = choosing the
 * destination), duppath 0x36a8e, dupnams 0x36ade, cpylen 0x36ae2, dupnsel
 * 0x36ae4, dupmark 0x36ae6 and dupcat 0x36ae8.
 *
 * FLAGS: base plus as68 -c, c068 -c -Z, c168 -M -Q.
 */
#include "portab.h"

#include "colours.h"
#include "coords.h"
#include "dialog.h"
#include "dupscr.h"
/*
 * edchar() returns a BYTE, but the calls here were compiled against
 * a WORD declaration; EDCHAR_WORD keeps edinsdel.h from declaring it BYTE.
 */
#define EDCHAR_WORD
EXTERN WORD edchar();			/* 0x10842 */

#include "commons.h"
#include "dlgpoll.h"
#include "dlgtone.h"
#include "dokey.h"
#include "dupmode.h"
#include "eddisp.h"
#include "edinsdel.h"
#include "editor.h"
#include "edmarks.h"
#include "edsel.h"
#include "fillrec.h"
#include "menu.h"
#include "mnusel.h"
#include "osbind.h"
#include "prntat.h"
#include "tnkpane.h"
#include "txtprnt.h"

/*
 * The bss run 0x36a8c..0x36bee, laid out here by c068 -G in the image's
 * order.  Its users are the 24 modules dupmode.c through idinfo.c (the
 * Duplicator, the button panel, search, the text editor, the ID screens);
 * this is the first of them in link order, and the others read it through dupmode.h.
 */
WORD dupdest;			/* 0x36a8c */
BYTE duppath[80];		/* 0x36a8e */
LONG dupnams;			/* 0x36ade */
WORD cpylen;			/* 0x36ae2 */
WORD dupnsel;			/* 0x36ae4 */
BYTE dupmark;			/* 0x36ae6 */
WORD dupcat;			/* 0x36ae8 */
WORD edscrl;			/* 0x36aea */
BYTE edspcl;			/* 0x36aec */
BYTE edrepl[16];		/* 0x36aee */
BYTE edshpnt;			/* 0x36afe */
WORD pnlncol;			/* 0x36b00 */
WORD butrows;			/* 0x36b02 */
WORD pnldx;			/* 0x36b04 */
WORD pnlx;			/* 0x36b06 */
BYTE srchstr[16];		/* 0x36b08 */
WORD pnldy;			/* 0x36b18 */
WORD pnlbw;			/* 0x36b1a */
WORD pnly;			/* 0x36b1c */
BYTE edfound;			/* 0x36b1e */
WORD pnlnrow;			/* 0x36b20 */
WORD edmaxln;			/* 0x36b22 */
struct edbuf *edbufp;		/* 0x36b24 */
struct edbuf edbufs[4];		/* 0x36b28 */
WORD edline;			/* 0x36ba0 */
BYTE *edcur;			/* 0x36ba2 */
BYTE *edbase;			/* 0x36ba6 */
struct edwin *edwin;		/* 0x36baa */
BYTE *edend;			/* 0x36bae */
WORD edsvsiz;			/* 0x36bb2 */
struct edwin edwins[2];		/* 0x36bb4 */
BYTE *edsvtxt;			/* 0x36be0 */
BYTE edfilt;			/* 0x36be4 */
LONG edbtime;			/* 0x36be6 */
WORD edpane;			/* 0x36bea */
WORD dlgres;			/* 0x36bec */

BYTE *dupexts[] = { "DSN", "FLD", "CAP", "SIM", "TNK" };

BOOLEAN rdcopy(fd)
WORD fd;
{
	return ((cpylen = Fread(fd, mempool, 10240)) >= 0);
}

BOOLEAN wrcopy(fd)
WORD fd;
{
	return (Fwrite(fd, mempool, cpylen) == cpylen);
}

VOID catbtn(item)
WORD item;
{
	DLItem(DU_CAT + dupcat, DC_DISABLED);
	DLItem(item, DS_DISABLED);
	dupcat = item - DU_CAT;
	fsext(dupexts[dupcat]);
}

VOID dupmenu()
{
	WORD	m;

	switch ((m = mnusel()) >> 8) {
	case MB_DESK:
		dokey(m & 0xff);
		break;
	case MB_DUP:
		nxtscr = SCR_MAIN;
		break;
	}
}

VOID dupsel(key)
WORD key;
{
	BYTE	c;

	if (fsenter(key)) {
		if (dupdest)
			beep();
		else {
			if ((BYTE) edchar() == 127)
				c = ' ';
			else
				c = 127;
			if (eddelc()) {
				EdInsChr(c);
				edmove(-1);
				EdDisplay(0);
			}
		}
	}
}

VOID dupmsg(s1, s2, s3)
BYTE *s1;
BYTE *s2;
BYTE *s3;
{
	fillrec(AT_FAR(-25), AT(8), AT_FAR(-8), AT(76), CLR_WHITE);
	prntat(AT_FAR(-25), AT(8), TX_INVERSE, s1);
	prntat(AT_FAR(-19), AT(8), TX_INVERSE, s2);
	prntat(AT_FAR(-13), AT(8), TX_INVERSE, s3);
}

VOID dupmode(dest)
WORD dest;
{
	if (dupdest == dest) {
		return;
	}
	dlgeach(DU_CAT, DU_CATLAST, dest ? DS_DISABLED : DC_DISABLED);
	if (!dest)
		DLItem(DU_CAT + dupcat, DS_DISABLED);
	DLItem(DU_DEST, DA_TEXT, dest ? "Copy" : "Destination");
	DLItem(DU_CLEAR, DA_TEXT, dest ? "Cancel" : "Clear");
	prntat(AT(12), AT(20), TX_INVERSE,
	    dupdest ? "  Source   " : "Destination");
	if (dest)
		dupmsg("Please use Drive", "and File menus to", "select the DEST.");
	else
		dupmsg("Select the files", "to be duplicated", "then press DEST.");
	fsext(dest ? "$$$" : dupexts[dupcat]);
	dupdest = dest;
}

VOID dupclr()
{
	switch (dupdest) {
	case 0:
		edsetmk(MK_POINT);
		edmark(MK_START);
		dupnsel = 0;
		while (edmkpos(MK_END) > 0) {
			if ((BYTE) edchar() == 127 && eddelc())
				EdInsChr(' ');
			ednextl();
		}
		edmark(MK_POINT);
		EdDisplay(0);
		break;
	case 1:
		dupmode(0);
		break;
	}
}

VOID dupwait()
{
	dupmsg("  ...COPYING...", "", "   PLEASE WAIT");
}
