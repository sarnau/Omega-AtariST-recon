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
#include "btllist.h"
#include "btlscr.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "ctrtext.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgpoll.h"
#include "dlgtone.h"
#include "drwdisp.h"
#include "fileact.h"
#include "fillrec.h"
#include "invget.h"
#include "keyget.h"
#include "mapset.h"
#include "menu.h"
#include "mnubar.h"
#include "mnuitem.h"
#include "mnuqry.h"
#include "omega.h"
#include "optset.h"
#include "pnltitl.h"
#include "posset.h"
#include "prntat.h"
#include "runsim.h"
#include "scrcopy.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "shwtank.h"
#include "stdlib.h"
#include "string.h"
#include "tdraw.h"
#include "tlib.h"
#include "tload.h"
#include "tmlist.h"
#include "tnkrec.h"
#include "tnkstep.h"
#include "tsave.h"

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
	Tdraw(AT_MID(-10), AT_MID(0), TG_ALWAYS, AL_BOX);
	pnltitl(AT_MID(-24), AT_MID(-48), 96, "Save the new positions");
	pnltitl(AT_MID(-18), AT_MID(-48), 96, "and restart, OR Resume");
	pnltitl(AT_MID(-12), AT_MID(-48), 96, "the current battle.");
	dlgnew();
	dlgadd(DI_PROC, tnkinfo,
	       DI_BUTTON, AT_MID(-2), AT_MID(20), "Resume", DA_IMG, IMG_SHORT,
	       DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, 'r',
	       DI_BUTTON, AT_MID(-2), AT_MID(-44), "Save", DA_IMG, IMG_SHORT,
	       DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, 's', DA_END);
	item = dlgrun(0L, 0L);
	scrflip();
	return (item - SQ_RESUME);
}

VOID btlopts()
{
	tnkicon = mnuopt6 = (BYTE) -1;
	optset(OPT_SATVIEW, 0);
	optset(OPT_NOGRAPH, 0);
	optset(OPT_B6, (BYTE) -1);
	mnuitem(RS_MENU, SN_SATVIEW, MA_UNCHECK);
}

WORD btlscr(n)
WORD n;
{
	TLoad(DISK_OPS, "DEBUG", TG_SCREEN);
	Tsetmap(tmapb);
	TLoad(DISK_OPS, "TERRAIN", TG_TERRAIN);
	Tsetmap(tmapa);
	TLoad(DISK_OPS, "POSIT", TG_PANEL);
	TLoad(DISK_OPS, "TANKS", TG_TANKS);
	setshow(0);
	Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
	Tdraw(AT(0), AT(0), TG_SCREEN, TL_BACKDROP);
	Tdraw(AT(0), AT(0), TG_PANEL, TL_BACKDROP);
	mnubar(2, MNU_DESK, MNU_SIM);
	mnuitem(RS_MENU, SN_BATTLES, MA_DISABLE);
	mnuitem(RS_MENU, SN_POSITION, MA_DISABLE);
	mnuitem(RS_MENU, SN_GRAPHICS, MA_DISABLE);
	mnuitem(RS_MENU, SN_SAVE, MA_DISABLE);
	dlgnew();
	dlgadd(DI_PROC, dlgnul, DS_EXIT,
	       DI_PROC, tnkinfo, DA_END);
	dlgadd(DI_KEY, pedkey, DA_END);
	posgrid((BYTE) -1, posdir);
	dlgadd(DI_PROC, tmlist, DA_POS, AT(74), AT(153), DA_H, BS_BARLEN,
	       DA_W, max(simcpu.numtank - BS_NROWS + 1, 0), DA_VAR, &lsttop,
	       DA_CALL, lstscrl,
	       DI_AREA, AT(69), AT(86), BS_TANKSH, BS_TANKSW, DA_CALL, tnkclik,
	       DA_END);
	btlopts();
	mnuopt7 = mnuqry(RS_MENU, SN_SOUND, MA_CHECK);
	optmenu();
	curtank = 0;
	lsttop = prevtop = 0;
	currow = INVGet(curtank, R_TANKY);
	curcol = INVGet(curtank, R_TANKX);
	mapset(curcol - 1, currow - 1);
	posmode = 1;
	posmtgl();
	drwlist();
	posinfo();
	drwdisp();
	nxtscr = NX_STAY;
	while (!nxtscr) {
		dlgrun(0L, 0L);
		btlmenu();
	}
	dlgend();
	Tfree(TG_TANKS);
	Tfree(TG_TERRAIN);
	Tfree(TG_SCREEN);
	Tfree(TG_PANEL);
	mnuitem(RS_MENU, SN_BATTLES, MA_ENABLE);
	mnuitem(RS_MENU, SN_POSITION, MA_ENABLE);
	mnuitem(RS_MENU, SN_SAVE, MA_ENABLE);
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
	if (key == 13 || key == K_KP5) {
		posmtgl();
		done = -1;
	} else if (rows == 5 && key > 126) {
		return (0);
	} else {
		t = -1;
		if (key == K_UP || key == '-' || key == '_')
			t = curtank - 1;
		else if (key == K_DOWN || key == '+' || key == '=')
			t = curtank + 1;
		else if ((idx = memchr(poskeys, sizeof(poskeys), (BYTE) key)) < sizeof(poskeys))
			t = idx;
		if (t < 0)
			t = 0;
		else if (t >= simcpu.numtank)
			t = simcpu.numtank - 1;
		done = -1;
		if (t != curtank) {
			oldtop = lsttop;
			lsttop = min(lsttop, t);
			lsttop = max(lsttop, t - BS_NROWS + 1);
			picktank(t);
			newtop = lsttop;
			lsttop = oldtop;
			DLItem(BS_SCROLL, DA_VALUE, newtop);
		}
	}
	if (!done)
		beep();
	return ((BYTE) -1);
}

VOID posinfo()
{
	fillrec(AT(13), AT(86), AT(29), AT(154), CLR_WHITE);
	ctrtext(AT(14), AT(86), 68, INK_TEXT, simcpu.tanknam[curtank]);
	prntat(AT(20), AT(88), INK_TEXT, "X,Y: %2d,%2d", INVGet(curtank,
	    R_TANKX), INVGet(curtank, R_TANKY));
	prntat(AT(24), AT(88), INK_TEXT, "Dir: %d\036", INVGet(curtank,
	    R_TANKDIR) * 45 % 360);
}

BYTE *posmnam[] = { "Location", "Direction" };	/* 0x31246 */

VOID posmtgl()
{
	posmode = 1 - posmode;
	fillrec(AT(59), AT(86), AT(63), AT(154), CLR_WHITE);
	prntat(AT(59), AT(88), INK_TEXT, "Select %s", posmnam[posmode]);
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
		if (INVGet(curtank, R_TANKDIR) != dir || INVGet(curtank, R_DRAWDIR) != dir) {
			INVSet(curtank, R_TANKDIR, dir);
			INVSet(curtank, R_DRAWDIR, dir);
			posshow();
		}
	} else if (!INVGet(curtank, R_ISDEAD)) {
		tnkstep(dir);
		INVSet(curtank, R_TANKDESTY, INVGet(curtank, R_TANKY));
		INVSet(curtank, R_TANKDESTX, INVGet(curtank, R_TANKX));
	}
	posinfo();
}
