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
 * dlgkey() moves the highlight with the arrow keys (264 up, 260 down, 13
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

EXTERN WORD mnusel();			/* 0x2293a -- (menu << 8) + item, then clear */
EXTERN VOID dokey();			/* 0x23832 -- the Omega menu's About box */
EXTERN BOOLEAN selopen();		/* 0x15428 -- the Open file selector */
EXTERN BOOLEAN selsave();		/* 0x154ae */
EXTERN VOID loadsim();			/* 0x24fb4 */
EXTERN BOOLEAN savesim();		/* 0x2c9f0 */
EXTERN WORD curpane();			/* 0x1d92e */
EXTERN WORD fsstep();			/* 0x14f66 */
EXTERN BYTE simscrl();			/* 0x2524e -- scroll the Other Tanks list, false at an end */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN WORD max();			/* 0x30824 */
EXTERN WORD min();			/* 0x30840 */
EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN VOID simclik();			/* 0x25320 */

EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN WORD nxtscr;			/* 0x390bc -- why the loop ended */
EXTERN WORD othtop;			/* 0x36fb8, first Other Tanks row shown */
EXTERN WORD curlist;			/* 0x390c6 */
EXTERN WORD cursel;			/* 0x390c8 */

VOID simmenu()
{
	WORD	cmd;

	switch ((cmd = mnusel()) >> 8) {
	case 1:
		dokey(cmd = cmd & 255);
		break;
	case 2:
		switch (cmd = cmd & 255) {
		case 2:
			nxtscr = 6;
			break;
		case 3:
			nxtscr = 5;
			break;
		case 4:
			if (selopen("SIM", simname))
				loadsim();
			nxtscr = 4;
			break;
		case 5:
			if (selsave("SIM", simname) && savesim())
				nxtscr = 2;
			else
				nxtscr = 4;
			break;
		case 6:
			nxtscr = 2;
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
		if (curlist == 12) {
			dy = (cursel - othtop) * 4;
			top = othtop;
			switch (key) {
			case 264:
				dy -= 4;
				if (dy < 0)
					if (!simscrl(12, -1))
						return (0);
				break;
			case 260:
				dy += 4;
				if (dy > 16)
					if (!simscrl(12, 1))
						return (0);
				break;
			case 13:
				break;
			default:
				return (0);
			}
			ntop = othtop;
			othtop = top;
			DLItem(13, 32, ntop);
		} else
			dy = 2;
		dy = max(dy, 0);
		dy = min(dy, 16);
		scalexy(dy + 8000 + 57, 8008, &y, &x);
		simclik(140, y, x);
		return ((BYTE) -1);
	case 2:
		if (curlist == 6) {
			if (key == 264 && fsstep(item, -1) || key == 260 && fsstep(item, 1)
			    || key == 13 && fsstep(item, 0))
				return ((BYTE) -1);
			return (0);
		} else
			simclik(6, -1);
		return ((BYTE) -1);
	default:
		return (0);
	}
}
