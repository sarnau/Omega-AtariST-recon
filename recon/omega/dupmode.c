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

EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID dlgeach();			/* 0xd906 */
EXTERN WORD EdInsChr();			/* 0x101a4 */
EXTERN VOID eddelc();			/* 0x1043a */
EXTERN WORD edchar();			/* 0x10842 */
EXTERN VOID edmove();			/* 0x10c5e */
EXTERN BOOLEAN ednextl();		/* 0x10d1e */
EXTERN VOID edsetmk();			/* 0x10f62 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN WORD edmkpos();			/* 0x1102c */
EXTERN VOID EdDisplay();		/* 0x110d2 */
EXTERN BOOLEAN fsenter();		/* 0x14e22 */
EXTERN VOID fsext();			/* 0x14f0c */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN WORD mnusel();			/* 0x2293a */
EXTERN VOID dokey();			/* 0x23832 */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN WORD Fwrite();			/* 0x2f7e8 */

EXTERN WORD dupdest;			/* 0x36a8c */
EXTERN WORD cpylen;			/* 0x36ae2 */
EXTERN WORD dupnsel;			/* 0x36ae4 */
EXTERN WORD dupcat;			/* 0x36ae8 */
EXTERN LONG mempool;			/* 0x390b2 */
EXTERN WORD nxtscr;			/* 0x390bc */

BYTE *dupexts[] = { "DSN", "FLD", "CAP", "SIM", "TNK" };

VOID dupmsg();
VOID dupmode();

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
	DLItem(10 + dupcat, 24);
	DLItem(item, 16);
	dupcat = item - 10;
	fsext(dupexts[dupcat]);
}

VOID dupmenu()
{
	WORD	m;

	switch ((m = mnusel()) >> 8) {
	case 1:
		dokey(m & 0xff);
		break;
	case 2:
		nxtscr = 2;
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
	fillrec(9975, 8008, 9992, 8076, 1);
	prntat(9975, 8008, -2, s1);
	prntat(9981, 8008, -2, s2);
	prntat(9987, 8008, -2, s3);
}

VOID dupmode(dest)
WORD dest;
{
	if (dupdest == dest) {
		return;
	}
	dlgeach(10, 14, dest ? 16 : 24);
	if (!dest)
		DLItem(10 + dupcat, 16);
	DLItem(8, 39, dest ? "Copy" : "Destination");
	DLItem(9, 39, dest ? "Cancel" : "Clear");
	prntat(8012, 8020, -2, dupdest ? "  Source   " : "Destination");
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
		edsetmk(2);
		edmark(0);
		dupnsel = 0;
		while (edmkpos(1) > 0) {
			if ((BYTE) edchar() == 127 && eddelc())
				EdInsChr(' ');
			ednextl();
		}
		edmark(2);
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
