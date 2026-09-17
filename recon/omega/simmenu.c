/*
 * SIMMENU.C - the sim setup screen's menu commands and its keyboard handler,
 * at 0x25a64.
 *
 * Two functions, 248 + 502 bytes, two link a6 frames and no tail gap,
 * between lsttitl.c (0x259d6) and fixmenu.c (0x25d52).  Both names are
 * simset.c's, which calls simmenu() once per dialog pass (0x24f6a) and hands
 * dlgkey() to dlgadd as item 7's key handler (0x24cea).
 *
 * simmenu() takes mnusel()'s (menu << 8) + item.  Menu 1 is the Omega menu,
 * passed to dokey(); menu 2 is the file menu: 2 and 3 leave for screens 6
 * and 5, 4 loads a .SIM, 5 saves one (and leaves for screen 2 only if both
 * the selector and the write succeed), 6 leaves for screen 2.
 *
 * dlgkey() moves the highlight with the arrow keys (K_UP, K_DOWN, 13
 * return).  In the Other Tanks list (pane 0, curlist 12) it steps the
 * highlight a line, scrolling at the ends -- scrolled and wound back so the
 * scroll bar can be told the new position, as simclik() does -- and then
 * replays the move as a keyboard click, code 128 + 12, at the highlight's
 * pixel position.  In the file pane (pane 2) it steps the file selector, or
 * makes the catalog current if it was not.  (BYTE) -1 says the key was used.
 *
 * Flags: -W for the widened (BYTE) -1 returns; c068 -j (the default arms are
 * reached by jmp) and -Z (the outer chain opens with cmp #0,R0, not tst);
 * as68 -x and -c (branches crossing the jmp's label or a case label stay
 * word-sized).
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "curpane.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "dokey.h"
#include "filesel.h"
#include "fsstep.h"
#include "keyget.h"
#include "loadsim.h"
#include "menu.h"
#include "mnusel.h"
#include "savesim.h"
#include "simclik.h"
#include "simmenu.h"
#include "simscrl.h"
#include "simset.h"
#include "slider.h"
#include "stdlib.h"

VOID simmenu()
{
	WORD	cmd;

	switch ((cmd = mnusel()) >> 8) {
	case MB_DESK:
		dokey(cmd = cmd & 255);
		break;
	case MB_SETUP:
		switch (cmd = cmd & 255) {
		case STP_TEAMS:
			nxtscr = SCR_TEAMS;
			break;
		case STP_POSITION:
			nxtscr = SCR_POSITION;
			break;
		case STP_LOAD:
			if (selopen("SIM", simname))
				loadsim();
			nxtscr = SCR_SIMSET;
			break;
		case STP_SAVE:
			if (selsave("SIM", simname) && savesim())
				nxtscr = SCR_MAIN;
			else
				nxtscr = SCR_SIMSET;
			break;
		case STP_EXIT:
			nxtscr = SCR_MAIN;
			break;
		}
		break;
	}
}

WORD dlgkey(item, key)
WORD item;
WORD key;
{
	WORD	pane;
	WORD	dy;
	WORD	x;
	WORD	y;
	WORD	top;
	WORD	ntop;

	pane = curpane();
	switch (pane) {
	case 0:
		if (curlist == SS_TANKS) {
			dy = (cursel - othtop) * CHR;
			top = othtop;
			switch (key) {
			case K_UP:
				dy -= CHR;
				if (dy < 0)
					if (!simscrl(SS_TANKS, SL_BACK))
						return (0);
				break;
			case K_DOWN:
				dy += CHR;
				if (dy > 16)
					if (!simscrl(SS_TANKS, SL_FWD))
						return (0);
				break;
			case 13:
				break;
			default:
				return (0);
			}
			ntop = othtop;
			othtop = top;
			DLItem(SS_SCROLL, DA_VALUE, ntop);
		} else
			dy = 2;
		dy = max(dy, 0);
		dy = min(dy, 16);
		scalexy(dy + AT(0) + 57, AT(8), &y, &x);
		simclik(140, y, x);
		return ((BYTE) -1);
	case 2:
		if (curlist == SS_FILES) {
			if (key == K_UP && fsstep(item, -1)
			    || key == K_DOWN && fsstep(item, 1)
			    || key == 13 && fsstep(item, 0))
				return ((BYTE) -1);
			return (0);
		} else
			simclik(SS_FILES, -1);
		return ((BYTE) -1);
	default:
		return (0);
	}
}
