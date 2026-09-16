/*
 * BTLSCR.C - the battle simulation's setup screen, its restart query and its
 * position editor, at 0x07e88..0x08786 (2302 bytes), and 186 bytes of .data
 * at 0x31236.  Eight link a6 frames, no tail gap.
 *
 *   0x07e88  saveqry  284  "Save the new positions and restart, OR Resume
 *                          the current battle." -- 0 Resume ('r'), 1 Save ('s')
 *   0x07fa4  btlopts   92  default display options, menu 2 item 4
 *   0x08000  btlscr   838  the screen: DEBUG/TERRAIN/POSIT/TANKS, dialog, loop
 *   0x08346  pedkey   414  dialog key proc (its pointer is at 0x8154):
 *                          Return toggles the edit mode, -/+ and 0..9 !@#$%
 *                          pick a tank, and the list is scrolled to it
 *   0x084e4  posinfo  228  the panel: tank name, "X,Y" and "Dir"
 *   0x085c8  posmtgl  100  toggle posmode, repaint "Select Location/Direction"
 *   0x0862c  posshow   48  repaint the tank sprite if icons shown, then panel
 *   0x0865c  posdir   298  direction key (key - 3 is the compass 0..7; key 11
 *                          toggles the mode): turn, or step with tnkstep()
 *
 * saveqry is btllist.c's placeholder fn7e88, called only from btlmenu's
 * menu 2/1 arm (0x8b88).  btlopts is called only from btlscr (0x81f4).
 * btlscr is reached only from the screen dispatcher (jsr at 0x2c730).
 *
 * ONE FILE, AND THE DATA PROVES IT.  This range was two files, btlscr.c and
 * posedit.c (0x8346).  The image's .data at 0x31236 is poskeys and posmnam,
 * then btlscr's literals, then posedit's "X,Y: %2d,%2d" and "Dir: %d\036",
 * then posmnam's "Location" and "Direction", then "Select %s".  As two files
 * the two tables would follow btlscr's literals; one file with posmnam
 * defined between posinfo and posmtgl lays the 186 bytes out exactly.  The
 * bss agrees: posmode 0x36770, which only posedit's functions use, was
 * already this file's.  The text concatenates byte-identically under the
 * union of the two flag sets.
 *
 * NAMES.  All COINED: saveqry, btlopts, btlscr, and pedkey (not poskey:
 * posset.c has poskey at 0x17e72), posinfo, posmtgl, posshow, posdir,
 * poskeys 0x31236 (16 bytes, "1234567890!@#$%"), posmnam 0x31246
 * ({"Location", "Direction"}) and posmode 0x36770.  tmapa 0x357f2 and tmapb
 * 0x35802 are posset.c's, whose TLoad/Tsetmap pairs push the same two
 * addresses.
 *
 * BOUNDARY with btllist.c at 0x08786: no flag conflict -- the two
 * concatenate byte-identically under the union of their flags (with
 * -@usizeof), and sizeof(poskeys) is the one spelling of the memchr bound
 * that fits both.
 *
 * FLAGS: c068 -G -c -S; c168 the base plus -W (ext.w on a (BYTE) -1
 * argument) and -@bconst (tnkicon = mnuopt6 = (BYTE) -1 loads d0 with
 * move.b, no ext).
 */
#include "portab.h"
#include "menu.h"
#include "stdlib.h"
#include "string.h"

EXTERN VOID drwlist();			/* 0x8786 */
EXTERN VOID picktank();			/* 0x886e -- btllist.c */
EXTERN VOID tnkclik();			/* 0x8896 */
EXTERN VOID lstscrl();			/* 0x898c */
EXTERN VOID optmenu();			/* 0x8a3c */
EXTERN VOID btlmenu();			/* 0x8b4c */
EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN VOID dlgend();			/* 0xd86a */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID Tsetmap();			/* 0x15fe6 */
EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID posgrid();			/* 0x17ebe */
EXTERN WORD curpane();			/* 0x1d92e */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID optset();			/* 0x202f4 */
EXTERN VOID drwdisp();			/* 0x2167c */
EXTERN VOID shwtank();			/* 0x2174c */
EXTERN VOID tnkstep();			/* 0x21b20 */
EXTERN VOID mapset();			/* 0x21d16 */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN WORD mnuqry();			/* 0x227ae */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID mnubar();			/* 0x237a8 */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID tmlist();			/* 0x27e00 */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID scrcopy();			/* 0x29e16 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN WORD INVGet();			/* 0x2cdde */
EXTERN VOID INVSet();			/* 0x2ce54 */
EXTERN VOID beep();			/* 0x2cfac */

EXTERN BYTE tmapa[];			/* 0x357f2 */
EXTERN BYTE tmapb[];			/* 0x35802 */
EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN BYTE tanknam[][9];		/* 0x38f94 */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE curtank;			/* 0x390da */
EXTERN BYTE currow;			/* 0x390e2 */
EXTERN BYTE curcol;			/* 0x39142 */

WORD pedkey();
VOID posinfo();
VOID posmtgl();
VOID posdir();

/*
 * This file's own bss (c068 -G), in the image's order: 0x36770..0x3677c.
 */
WORD posmode;			/* 0x36770 */
WORD lsttop;			/* 0x36772 */
BYTE mnuopt6;			/* 0x36774 */
WORD prevtop;			/* 0x36776 */
BYTE mnuopt7;			/* 0x36778 */
BYTE tnkicon;			/* 0x3677a */

BOOLEAN saveqry()
{
	WORD	item;

	scrcopy();
	setshow((BYTE) -1);
	Tdraw(11990, 12000, 0, 40);
	pnltitl(11976, 11952, 96, "Save the new positions");
	pnltitl(11982, 11952, 96, "and restart, OR Resume");
	pnltitl(11988, 11952, 96, "the current battle.");
	dlgnew();
	dlgadd(8, tnkinfo,
	       1, 11998, 12020, "Resume", 37, 42, 38, 209, 21, 32, 114,
	       1, 11998, 11956, "Save", 37, 42, 38, 209, 21, 32, 115,
	       0);
	item = dlgrun(0L, 0L);
	scrflip();
	return (item - 1);
}

VOID btlopts()
{
	tnkicon = mnuopt6 = (BYTE) -1;
	optset(2, 0);
	optset(1, 0);
	optset(64, (BYTE) -1);
	mnuitem(2, 4, MA_UNCHECK);
}

WORD btlscr(n)
WORD n;
{
	TLoad(1, "DEBUG", 1);
	Tsetmap(tmapb);
	TLoad(1, "TERRAIN", 3);
	Tsetmap(tmapa);
	TLoad(1, "POSIT", 2);
	TLoad(1, "TANKS", 4);
	setshow(0);
	Tdraw(8000, 8000, 0, 41);
	Tdraw(8000, 8000, 1, 0);
	Tdraw(8000, 8000, 2, 0);
	mnubar(2, 0, 13);
	mnuitem(2, 2, MA_DISABLE);
	mnuitem(2, 3, MA_DISABLE);
	mnuitem(2, 6, MA_DISABLE);
	mnuitem(2, 8, MA_DISABLE);
	dlgnew();
	dlgadd(8, dlgnul, 20, 8, tnkinfo, 0);
	dlgadd(7, pedkey, 0);
	posgrid((BYTE) -1, posdir);
	dlgadd(8, tmlist, 40, 8074, 8153, 42, 11, 36, max(numtank - 5 + 1, 0),
	       35, &lsttop, 34, lstscrl,
	       5, 8069, 8086, 25, 68, 34, tnkclik, 0);
	btlopts();
	mnuopt7 = mnuqry(2, 7, MA_CHECK);
	optmenu();
	curtank = 0;
	lsttop = prevtop = 0;
	currow = INVGet(curtank, 23);
	curcol = INVGet(curtank, 22);
	mapset(curcol - 1, currow - 1);
	posmode = 1;
	posmtgl();
	drwlist();
	posinfo();
	drwdisp();
	nxtscr = 0;
	while (!nxtscr) {
		dlgrun(0L, 0L);
		btlmenu();
	}
	dlgend();
	Tfree(4);
	Tfree(3);
	Tfree(1);
	Tfree(2);
	mnuitem(2, 2, MA_ENABLE);
	mnuitem(2, 3, MA_ENABLE);
	mnuitem(2, 8, MA_ENABLE);
	return (nxtscr);
}

BYTE poskeys[16] = "1234567890!@#$%";	/* 0x31236 */

WORD pedkey(item, key)
WORD item;
WORD key;
{
	WORD	idx;
	WORD	t;
	WORD	rows;
	WORD	newtop;
	WORD	oldtop;
	BYTE	done;

	done = 0;
	rows = !curpane() ? 7 : 5;
	if (key == 13 || key == 256) {
		posmtgl();
		done = -1;
	} else if (rows == 5 && key > 126) {
		return (0);
	} else {
		t = -1;
		if (key == 264 || key == '-' || key == '_')
			t = curtank - 1;
		else if (key == 260 || key == '+' || key == '=')
			t = curtank + 1;
		else if ((idx = memchr(poskeys, sizeof(poskeys), (BYTE) key)) < sizeof(poskeys))
			t = idx;
		if (t < 0)
			t = 0;
		else if (t >= numtank)
			t = numtank - 1;
		done = -1;
		if (t != curtank) {
			oldtop = lsttop;
			lsttop = min(lsttop, t);
			lsttop = max(lsttop, t - 5 + 1);
			picktank(t);
			newtop = lsttop;
			lsttop = oldtop;
			DLItem(12, 32, newtop);
		}
	}
	if (!done)
		beep();
	return ((BYTE) -1);
}

VOID posinfo()
{
	fillrec(8013, 8086, 8029, 8154, 1);
	ctrtext(8014, 8086, 68, 16, tanknam[curtank]);
	prntat(8020, 8088, 16, "X,Y: %2d,%2d", INVGet(curtank, 22), INVGet(curtank, 23));
	prntat(8024, 8088, 16, "Dir: %d\036", INVGet(curtank, 19) * 45 % 360);
}

BYTE *posmnam[] = { "Location", "Direction" };	/* 0x31246 */

VOID posmtgl()
{
	posmode = 1 - posmode;
	fillrec(8059, 8086, 8063, 8154, 1);
	prntat(8059, 8088, 16, "Select %s", posmnam[posmode]);
}

VOID posshow()
{
	if (tnkicon && mnuopt6)
		shwtank(curtank);
	posinfo();
}

VOID posdir(key)
WORD key;
{
	WORD	dir;

	dir = key - 3;
	if (key == 11) {
		posmtgl();
		return;
	}
	if (posmode == 1) {
		if (INVGet(curtank, 19) != dir || INVGet(curtank, 62) != dir) {
			INVSet(curtank, 19, dir);
			INVSet(curtank, 62, dir);
			posshow();
		}
	} else if (!INVGet(curtank, 61)) {
		tnkstep(dir);
		INVSet(curtank, 21, INVGet(curtank, 23));
		INVSet(curtank, 20, INVGet(curtank, 22));
	}
	posinfo();
}
