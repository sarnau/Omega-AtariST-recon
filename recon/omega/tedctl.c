/*
 * TEDCTL.C - the terrain editor's mode setters, control nudger, click
 * handler, menu states, save query and block/map file bodies, at
 * 0x00fc0..0x0178e (1998 bytes, thirteen link a6 frames, no tail gap).
 *
 *   0x0fc0  tepen     78  set teplop and option bit 16; teshblk follows
 *   0x100e  tesetmd   78  set temode and option bit 8; teshblk follows
 *   0x105c  teinit   116  reset the editor (called once, terscr 0xbd8)
 *   0x10d0  ctlbump  476  nudge control `which' (2 map x, 3 map y, 4 tile
 *                         or block palette) by delta: +-1 steps one, +-2
 *                         steps tectstp[]; clamp to 0..tectmax[]; store
 *                         directly or through DLItem; then scroll the map
 *                         (2, 3) or the palette (4) by the change
 *   0x12ac  teclik   512  click handler of dialog items 5 (map) and 6
 *                         (palette); x < 0 is the no-click call
 *   0x14ac  temodmn  136  menu 4 items 3/4 checked by mode, 6/7/8 reset
 *   0x1534  temnuf   144  menu states for battlefield mode (terscr 0xd60)
 *   0x15c4  temnub   118  menu states for blocks mode (terscr 0xd68)
 *   0x163a  teplmnu   70  menu 4 items 6/7 by the pen state
 *   0x1680  tesave   114  "Save changes to Battlefield/Blocks?": Yes saves
 *                         (tefsave / tebsave), No proceeds, Cancel stops
 *   0x16f2  teblkrd   52  Fread the 1000 block bytes; result in tefirst
 *   0x1726  tefldwr   52  Fwrite the 64x64 fldmap
 *   0x175a  teblkwr   52  Fwrite the 1000 block bytes
 *
 * teblkrd/tefldwr/teblkwr are reached only through longwords (0x1c66,
 * 0x18ee, 0x1cca: handed to the file routines at 0x178e..0x1df2).  ctlbump
 * is also a longword (terscr's dlgadd) and has jsr callers in tnkstep.c
 * and 0x180d2/0x18100; teclik is a longword only.
 *
 * The tables 0x30c7c..0x30ce1 belong to the editor's file (terscr.c) and
 * are declared here: tectmax {61,61,23,39}, tectstp {9,9,4,1}, tectold
 * {omapx, omapy, otefsel, otebsel}, tectvar {mapx, mapy, tefsel, tebsel},
 * tesvnam {"Battlefield", "Blocks"}.  fldmap is declared [64][64] because
 * tefldwr compares Fwrite's count with sizeof(fldmap): c068 -S makes it
 * unsigned and -@usizeof then gives cmp.w, not -K's cmpi.w (0x1740).
 *
 * NAMES.  Adopted from terscr.c / temode.c / terundo.c: tepen, tesetmd,
 * teinit, teclik, temnuf, temnub, teplmnu, tesave, teuprep and
 * all te* data except the COINED ones.  COINED here: temodmn, teblkrd,
 * tefldwr, teblkwr; data tectlup 0x30c80 (route ctlbump's value through
 * DLItem), tectmax, tectstp, tectold, tectvar, tesvnam, teblkno 0x364b0
 * (drwfld.c's block index), te6496 0x36496.  Callees teblkpl, tepaint 0x2704, temapsc,
 * tepalpk and tetilsl are teblock.c's and tepalpk.c's.
 * tepalsc, tecpblk and temark are tepalet.c's.
 *
 * FLAGS: c068 -s -c -S; c168 base plus -W -K -@bconst -1 -@usizeof -Q
 * -@right -@rightnr -@relzasg -@ccbconst -@idxfree and the new -@mulhard,
 * -@idxown, -@relzaext; as68 -j -k -q -r -m -g.
 */
#include "portab.h"

EXTERN VOID DLItem();			/* 0xd890 */
EXTERN BYTE savechg();			/* 0x154d0 */
EXTERN WORD optchk();			/* 0x202ac */
EXTERN VOID optset();			/* 0x202f4 */
EXTERN VOID fldclr();			/* 0x2041a */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN BYTE mouclik();			/* 0x2ba7e */
EXTERN VOID unscale();			/* 0x2c002 */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN WORD Fwrite();			/* 0x2f7e8 */
EXTERN WORD abs();			/* 0x3080a */
EXTERN WORD max();			/* 0x30824 */
EXTERN WORD min();			/* 0x30840 */
EXTERN BYTE tefsave();			/* 0x01826 -- tefile.c */
EXTERN VOID tebsave();			/* 0x01ca0 -- tefile.c */
EXTERN VOID teblkpl();			/* 0x025d8 -- teblock.c: Block Plop */
EXTERN VOID tepaint();			/* 0x02704 -- teblock.c/tepalpk.c: paint a tile at (r, c) */
EXTERN VOID temapsc();			/* 0x028f8 -- teblock.c/tepalpk.c: scroll the map */
EXTERN BYTE tepalpk();			/* 0x02a70 -- tepalpk.c (a WORD there; BYTE gives the same bytes here) */
EXTERN VOID tetilsl();			/* 0x02b4a -- teblock.c/tepalpk.c: select a tile (old, new) */
EXTERN VOID tepalsc();			/* 0x02d22 -- tepalet.c: scroll the palette */
EXTERN VOID tecpblk();			/* 0x02f38 -- tepalet.c: copy the marked squares into the block */
EXTERN VOID temark();			/* 0x030d6 -- tepalet.c: toggle the mark under a point */
EXTERN VOID teuprep();			/* 0x035a0 -- terundo.c */

EXTERN BYTE tefirst;			/* 0x30c7c -- terscr.c */
EXTERN BYTE teptile;			/* 0x30c7e -- temode.c */
EXTERN BYTE tectlup;			/* 0x30c80 -- COINED */
EXTERN WORD tectmax[];			/* 0x30c82 */
EXTERN WORD tectstp[];			/* 0x30c8a */
EXTERN WORD *tectold[];			/* 0x30c92 */
EXTERN WORD *tectvar[];			/* 0x30ca2 */
EXTERN BYTE *tesvnam[];			/* 0x30cb2 */
EXTERN BYTE te6496;			/* 0x36496 -- COINED, cleared by teinit */
EXTERN WORD otefsel;			/* 0x36498 -- terscr.c */
EXTERN BYTE tetile;			/* 0x3649a -- temode.c */
EXTERN BYTE temode;			/* 0x3649e -- terscr.c */
EXTERN WORD tefsel;			/* 0x364a2 -- terscr.c */
EXTERN BYTE tebdirt;			/* 0x364a4 */
EXTERN BYTE teshblk;			/* 0x364a6 -- terscr.c */
EXTERN BYTE tefdirt;			/* 0x364a8 */
EXTERN BYTE teuop;			/* 0x364aa -- terundo.c */
EXTERN BYTE *blkbuf;			/* 0x364ac */
EXTERN BYTE teblkno;			/* 0x364b0 -- COINED, current block */
EXTERN BYTE teplop;			/* 0x364b6 -- terundo.c */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE currow;			/* 0x390e2 */
EXTERN BYTE curcol;			/* 0x39142 */
EXTERN WORD optword;			/* 0x39278 */
EXTERN BYTE fldmap[64][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

VOID tepen(on)
BYTE	on;
{
	teplop = on;
	optset(16, on);
	teshblk = (on == 1 && temode == 1);
}

VOID tesetmd(on)
BYTE	on;
{
	temode = on;
	optset(8, on);
	teshblk = (on == 1 && teplop == 1);
}

VOID teinit()
{
	fldclr();
	optword = 0;
	optset(4, (BYTE) -1);
	tepen(1);
	tesetmd(0);
	currow = curcol = 1;
	tetile = teblkno = 0;
	te6496 = 0;
	tefdirt = tebdirt = 0;
}

VOID ctlbump(which, delta)
WORD	which;
WORD	delta;
{
	WORD	dir;
	WORD	val;
	WORD	idx;
	BYTE	opt;

	opt = optchk(4);
	if (!opt)
		tectlup = 0;
	idx = which - 2;
	if (which == 4 && temode == 1)
		idx++;
	val = *tectvar[idx];
	if (abs(delta) == 1)
		val += delta;
	else if (abs(delta) == 2)
		val += tectstp[idx] * (delta / abs(delta));
	val = min(val, tectmax[idx]);
	val = max(val, 0);
	if (tectlup && opt)
		DLItem(which, 32, val);
	else
		*tectvar[idx] = val;
	delta = val - *tectold[idx];
	if (which == 2 || which == 3) {
		dir = which == 3 ? (delta > 0 ? 4 : 8) : (delta > 0 ? 6 : 2);
		temapsc(dir, abs(delta), opt, opt ? tectlup == 0 : 0);
	} else
		tepalsc(val);
	*tectold[idx] = val;
}

VOID teclik(which, x, y)
WORD	which;
WORD	x;
WORD	y;
{
	WORD	r;
	WORD	c;
	BYTE	t;

	if (x < 0) {
		if (temode == 1) {
			if (teplop == 1)
				teblkpl();
			else
				tecpblk();
		}
	} else {
		unscale(8000, 8000, x, y, &r, &c);
		r += 8000;
		c += 8000;
		if (which == 5) {
			if (temode == 0) {
				if (teplop == 1) {
					while ((BYTE) -1) {
						if (tetile != teptile || teuop == 26) {
							teuop = 6;
							teuprep();
							teptile = tetile;
						}
						tepaint(r, c);
						if (mouclik(&x, &y)) {
							break;
						}
						unscale(8000, 8000, x, y, &r, &c);
						r += 8000;
						c += 8000;
					}
				}
			} else if (teplop == 1)
				teblkpl();
			else
				temark(r, c);
		} else if (which == 6) {
			if (temode == 0) {
				if ((t = tepalpk(r, c)) >= 0) {
					DLItem(4, 32, tefsel + (t / 4 - tetile / 4));
					tetilsl(tetile, t);
					otefsel = tefsel;
				} else
					beep();
			} else if (teplop == 0)
				tecpblk();
		}
	}
}

VOID temodmn(on)
BYTE	on;
{
	mnuitem(4, 3, on ? 18 : 26);
	mnuitem(4, 4, on ? 26 : 18);
	mnuitem(4, 6, 26);
	mnuitem(4, 7, 18);
	mnuitem(4, 8, 26);
}

VOID temnuf()
{
	mnuitem(2, 8, 24);
	mnuitem(2, 9, 24);
	mnuitem(3, 5, 16);
	mnuitem(3, 6, 16);
	mnuitem(4, 6, 24);
	mnuitem(4, 8, 16);
	temodmn((BYTE) -1);
}

VOID temnub()
{
	mnuitem(2, 8, 16);
	mnuitem(2, 9, 16);
	mnuitem(3, 5, 24);
	mnuitem(4, 6, 16);
	mnuitem(4, 8, 24);
	temodmn(0);
}

VOID teplmnu(on)
BYTE	on;
{
	mnuitem(4, 6, on ? 18 : 26);
	if (on)
		mnuitem(4, 7, 26);
	return;
}

BYTE tesave(which)
WORD	which;
{
	BYTE	ans;
	BYTE	ok;

	nxtscr = -1;
	ans = savechg(tesvnam[which]);
	ok = -1;
	if (ans == 1) {
		if (which == 0) {
			if (!tefsave())
				ok = 0;
		} else
			tebsave();
	} else
		ok = (ans == 2);
	return ok;
}

BYTE teblkrd(fd)
WORD	fd;
{
	tefirst = (Fread(fd, blkbuf, 1000) == 1000);
	return tefirst;
}

BYTE tefldwr(fd)
WORD	fd;
{
	tefirst = (Fwrite(fd, fldmap, sizeof(fldmap)) == sizeof(fldmap));
	return tefirst;
}

BYTE teblkwr(fd)
WORD	fd;
{
	tefirst = (Fwrite(fd, blkbuf, 1000) == 1000);
	return tefirst;
}
