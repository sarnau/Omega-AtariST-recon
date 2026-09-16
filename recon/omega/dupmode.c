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

EXTERN LONG mempool;			/* 0x390b2 */
EXTERN WORD nxtscr;			/* 0x390bc */

/*
 * edbswap.c's text-buffer structures, needed here only for the bss below.
 */
struct edmark {
	WORD mk_pos;
	WORD mk_line;
};

struct edbuf {
	BYTE *eb_text;			/* +0 */
	WORD eb_size;			/* +4 capacity */
	struct edmark eb_mk[6];		/* +6 mark 1 is the length, 2 the point */
};

struct edwin {
	WORD ew_0;		/* +0 the edit buffer shown */
	WORD ew_top;		/* +2 */
	WORD ew_left;		/* +4 */
	WORD ew_rows;		/* +6 */
	WORD ew_cols;		/* +8 */
	WORD ew_row;		/* +10 cursor row */
	WORD ew_col;		/* +12 cursor column */
	WORD ew_14;		/* +14 the line flagged by ew_18 */
	BYTE ew_sel;		/* +16 selection shown */
	BYTE ew_17;		/* +17 redraw the whole window */
	BYTE ew_18;		/* +18 redraw line ew_14 */
	BYTE ew_curon;		/* +19 cursor block drawn */
	BYTE ew_blink;		/* +20 cursor blinking */
};

/*
 * The bss run 0x36a8c..0x36bee, laid out here by c068 -G in the image's
 * order.  Its users are the 24 modules dupmode.c through idinfo.c (the
 * Duplicator, the button panel, search, the text editor, the ID screens);
 * this is the first of them in link order, and the others keep EXTERNs.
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
