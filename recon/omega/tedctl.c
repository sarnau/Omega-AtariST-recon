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
 * The tables 0x30c7c..0x30ce1 are defined in terscr.c and declared here: tectmax {61,61,23,39}, tectstp {9,9,4,1}, tectold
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
#include "commons.h"
#include "coords.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "dlgtone.h"
#include "fldclr.h"
#include "menu.h"
#include "mnuitem.h"
#include "mouclik.h"
#include "optchk.h"
#include "optset.h"
#include "osbind.h"
#include "savechg.h"
#include "slider.h"
#include "stdlib.h"
#include "teblock.h"
#include "tedctl.h"
#include "tefile.h"
#include "tepalet.h"
#include "tepalpk.h"
#include "terscr.h"
#include "terundo.h"
#include "unscale.h"

VOID tepen(on)
BYTE	on;
{
	teplop = on;
	optset(OPT_PLOP, on);
	teshblk = (on == TEP_PLOP && temode == TEM_BLOCKS);
}

VOID tesetmd(on)
BYTE	on;
{
	temode = on;
	optset(OPT_BLOCKS, on);
	teshblk = (on == TEM_BLOCKS && teplop == TEP_PLOP);
}

VOID teinit()
{
	fldclr();
	optword = 0;
	optset(OPT_TERRED, (BYTE) -1);
	tepen(TEP_PLOP);
	tesetmd(TEM_TILES);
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

	opt = optchk(OPT_TERRED);
	if (!opt)
		tectlup = 0;
	idx = which - TE_MAPX;
	if (which == TE_PALSCR && temode == TEM_BLOCKS)
		idx++;
	val = *tectvar[idx];
	if (abs(delta) == SL_FWD)
		val += delta;
	else if (abs(delta) == SL_PAGEFWD)
		val += tectstp[idx] * (delta / abs(delta));
	val = min(val, tectmax[idx]);
	val = max(val, 0);
	if (tectlup && opt)
		DLItem(which, DA_VALUE, val);
	else
		*tectvar[idx] = val;
	delta = val - *tectold[idx];
	if (which == TE_MAPX || which == TE_MAPY) {
		dir = which == TE_MAPY ? (delta > 0 ? 4 : 8)
		    : (delta > 0 ? 6 : 2);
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
		if (temode == TEM_BLOCKS) {
			if (teplop == TEP_PLOP)
				teblkpl();
			else
				tecpblk();
		}
	} else {
		unscale(AT(0), AT(0), x, y, &r, &c);
		r += AT(0);
		c += AT(0);
		if (which == TE_MAP) {
			if (temode == TEM_TILES) {
				if (teplop == TEP_PLOP) {
					while ((BYTE) -1) {
						if (tetile != teptile
						    || teuop
						    == UO_UNDONE + UO_PEN) {
							teuop = UO_PEN;
							teuprep();
							teptile = tetile;
						}
						tepaint(r, c);
						if (mouclik(&x, &y)) {
							break;
						}
						unscale(AT(0), AT(0), x, y, &r, &c);
						r += AT(0);
						c += AT(0);
					}
				}
			} else if (teplop == TEP_PLOP)
				teblkpl();
			else
				temark(r, c);
		} else if (which == TE_PALETTE) {
			if (temode == TEM_TILES) {
				if ((t = tepalpk(r, c)) >= 0) {
					DLItem(TE_PALSCR, DA_VALUE,
					    tefsel + (t / 4 - tetile / 4));
					tetilsl(tetile, t);
					otefsel = tefsel;
				} else
					beep();
			} else if (teplop == TEP_COPY)
				tecpblk();
		}
	}
}

VOID temodmn(on)
BYTE	on;
{
	mnuitem(MB_FIELDEDIT, BED_TILES, on ? MA_CHECK : MA_UNCHECK);
	mnuitem(MB_FIELDEDIT, BED_BLOCKS, on ? MA_UNCHECK : MA_CHECK);
	mnuitem(MB_FIELDEDIT, BED_PEN, MA_UNCHECK);
	mnuitem(MB_FIELDEDIT, BED_PLOP, MA_CHECK);
	mnuitem(MB_FIELDEDIT, BED_COPY, MA_UNCHECK);
}

VOID temnuf()
{
	mnuitem(MB_FIELD, BFD_FILLMAP, MA_ENABLE);
	mnuitem(MB_FIELD, BFD_FILLSCR, MA_ENABLE);
	mnuitem(MB_BLOCK, BLK_CLEAR, MA_DISABLE);
	mnuitem(MB_BLOCK, BLK_CLEARCOPY, MA_DISABLE);
	mnuitem(MB_FIELDEDIT, BED_PEN, MA_ENABLE);
	mnuitem(MB_FIELDEDIT, BED_COPY, MA_DISABLE);
	temodmn((BYTE) -1);
}

VOID temnub()
{
	mnuitem(MB_FIELD, BFD_FILLMAP, MA_DISABLE);
	mnuitem(MB_FIELD, BFD_FILLSCR, MA_DISABLE);
	mnuitem(MB_BLOCK, BLK_CLEAR, MA_ENABLE);
	mnuitem(MB_FIELDEDIT, BED_PEN, MA_DISABLE);
	mnuitem(MB_FIELDEDIT, BED_COPY, MA_ENABLE);
	temodmn(0);
}

VOID teplmnu(on)
BYTE	on;
{
	mnuitem(MB_FIELDEDIT, BED_PEN, on ? MA_CHECK : MA_UNCHECK);
	if (on)
		mnuitem(MB_FIELDEDIT, BED_PLOP, MA_UNCHECK);
	return;
}

BYTE tesave(which)
WORD	which;
{
	BYTE	ans;
	BYTE	ok;

	nxtscr = NX_REPAINT;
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
