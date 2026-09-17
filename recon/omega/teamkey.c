/*
 * TEAMKEY.C - the roster screen's keyboard handler and menu handler,
 * at 0x26dd2..0x270ac (730 bytes).
 *
 * Two functions, two link a6 frames and no tail gap, between cntteam.c
 * (0x26d8e) and mnuproc.c (0x270ac).  Both names are teamsel.c's: it hands
 * listkey to dlgadd as the item list's key handler (the longword at 0x26028)
 * and calls simevnt once per dialog pass (0x26142).  Nothing else reaches
 * either.  They are the roster screen's twins of simmenu.c's dlgkey and
 * simmenu, which do the same two jobs for the sim setup screen.
 *
 *   listkey  0x26dd2  532  the arrow keys (K_UP, K_DOWN) and Return
 *   simevnt  0x26fe6  198  the menu bar: Omega menu to dokey, File menu
 *
 * listkey() asks curpane() which pane has the keyboard and maps it through
 * panes[] = {2, 1, 0} at 0x34914 onto a list -- 0 the tank pool, 1 and 2
 * the two teams.  If that list is the one shown (curlist), the highlight is
 * moved a slot (four units) up or down; stepping off either end of the pool
 * scrolls it with tkscrol(TS_POOL, SL_BACK or SL_FWD) and stops if the
 * scroll could not move, while the team lists do not scroll at all.  A pool move winds l_top back
 * and tells the scroll bar (item 3, message 32) the new top instead, which
 * is what simmenu.c's dlgkey does with othtop.  If another list is shown the
 * highlight goes to the first slot.  Either way the move is replayed as a
 * one-pass click (bit 7) on dialog item n + 4, the list itself, at the
 * slot's pixel position, and (BYTE) -1 says the key was taken.
 *
 * curpane() always answers -1 (curpane.c), so as shipped the > 2 test never
 * fires and panes[-1] is read -- the low byte of lists[2].l_top, which is 0:
 * the keyboard always drives the pool.
 *
 * simevnt(): mnusel()'s (menu << 8) + item.  File menu items 1 and 3 leave
 * for screens 4 and 5, 5 saves the simulation (screen 2 only if both the
 * selector and the write succeed, else screen 6 -- this screen again), 6
 * leaves for screen 2.
 *
 * NAMES.  listkey, simevnt, lists and the LIST fields are teamsel.c's and
 * lstdraw.c's.  COINED: panes (0x34914).  (lstdraw.c/teamsel.c call +4
 * l_x; it is the coordinate this module adds the slot offset to and hands
 * to scalexy() FIRST, the one dlgradio.c calls y.  The names are kept.)
 *
 * DATA.  "SIM" at 0x34a1c is this module's only literal and the last of the
 * roster screen's run (teamsel's at 0x349ba, lstdraw's "<None>" at 0x349f8,
 * selupd's at 0x34a00); the splash tables follow at 0x34a20.  lists[] and
 * panes[] are initialised data in front of the sim setup screen's strings
 * (0x34918), so they are not defined here.
 *
 * Flags: -W for the widened (BYTE) -1; -@idxreg and -@idxstore for the
 * lists[n].field loads and the l_top store; -@right for the element-first
 * `cursel - lists[n].l_top' and `pos > (lists[n].l_rows - 1) << 2'.
 * c068 -j (the default arm is reached by jmp); as68 -x and -c (branches
 * across that jmp's label or a case label stay word-sized).
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "curpane.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "dokey.h"
#include "filesel.h"
#include "keyget.h"
#include "lstdraw.h"
#include "menu.h"
#include "mnusel.h"
#include "roster.h"
#include "savesim.h"
#include "simset.h"
#include "slider.h"
#include "stdlib.h"
#include "teamkey.h"
#include "teamsel.h"

WORD listkey(item, key)
WORD item;
WORD key;
{
	WORD	pane;
	WORD	pos;
	WORD	c;
	WORD	r;
	WORD	n;
	WORD	ntop;
	WORD	top;

	pane = curpane();
	if (pane > 2)
		return (0);
	n = panes[pane];
	top = lists[n].l_top;
	if (n == curlist) {
		pos = (cursel - lists[n].l_top) << CHRSH;
		switch (key) {
		case K_UP:
			pos -= CHR;
			if (pos < 0) {
				if (n == 0) {
					if (!tkscrol(TS_POOL, SL_BACK))
						return (0);
				} else
					return (0);
			}
			break;
		case K_DOWN:
			pos += CHR;
			if (pos > (lists[n].l_rows - 1) << CHRSH) {
				if (n == 0) {
					if (!tkscrol(TS_POOL, SL_FWD))
						return (0);
				} else
					return (0);
			}
			break;
		case 13:
			break;
		default:
			return (0);
		}
		if (n == 0) {
			ntop = lists[n].l_top;
			lists[n].l_top = top;
			DLItem(TS_SCROLL, DA_VALUE, ntop);
		}
	} else
		pos = 2;
	pos = max(pos, 0);
	pos = min(pos, (lists[n].l_rows - 1) << CHRSH);
	scalexy(pos + lists[n].l_x, lists[n].l_y, &r, &c);
	lstclik((n + TS_POOL) | 128, r, c);
	return ((BYTE) -1);
}

VOID simevnt()
{
	WORD	cmd;

	switch ((cmd = mnusel()) >> 8) {
	case MB_DESK:
		dokey(cmd = cmd & 255);
		break;
	case MB_SETUP:
		switch (cmd = cmd & 255) {
		case STP_TANK:
			nxtscr = SCR_SIMSET;
			break;
		case STP_POSITION:
			nxtscr = SCR_POSITION;
			break;
		case STP_SAVE:
			if (selsave("SIM", simname) && savesim())
				nxtscr = SCR_MAIN;
			else
				nxtscr = SCR_TEAMS;
			break;
		case STP_EXIT:
			nxtscr = SCR_MAIN;
			break;
		}
		break;
	}
}
