/*
 * SIMCLIK.C - the two tank lists of the simulation-setup screen, at 0x25320.
 *
 * One function, 854 bytes, one link a6 frame and no tail gap.  It is a dialog
 * item handler, not a screen dispatcher: the screen at 0x24baa hangs it on
 * item 6 with DLItem(6, 34, simclik) at 0x24d46, and names it again as the
 * handler of the item-12 region (8057, 8008, 20, 62) in the dlgadd at
 * 0x24dce.  Item 6 is the tank catalog's list pane, built by 0x14cc4 from
 * base item 3; item 12 is the "Other Tanks" pane, five lines of nine-byte
 * names from list row othtop on (tanknam[othtop + 1..]) drawn four scan
 * lines apart from y 8057.
 *
 * A code of 128 or more says the click was synthesised from the keyboard.
 * The only thing the flag does is keep the drag loop from running: there is
 * no button being held, so the selection must not be tracked.  0x2596e calls
 * this with two arguments, simclik(6, -1), to make the catalog pane current
 * without a click -- which is what the y != -1 guard on catclik() is for.
 *
 * Clicking a live entry in the "Other Tanks" pane makes that pane current
 * (relabelling the action button "De-Select" and moving the caret out of the
 * catalog's edit field), then either fires the action button, if the line was
 * already the selection, or moves the highlight to it.  It then tracks the
 * mouse until the next click is picked up, scrolling a line at a time when
 * the pointer leaves the pane top or bottom.  The scroll is done through
 * simscrl() and then wound back, so that DLItem(13, 32, ntop) can move the
 * scroll bar and let the bar's own handler redraw -- othtop must be what it
 * was when the bar is told its new position.
 *
 * Flags: not -q -- every `8057 + (cursel - othtop) * 4' loads the constant
 * first and works the subtraction out afterwards.  -W for the ext.w that
 * widens edcurs((BYTE) -1), the same flag teamsel.c and credits.c need.
 * -9 folds the list's +9, (&tanknam[1])[...], into the lea.
 *
 * The empty-slot test is an if around the whole arm rather than an early
 * break: the original branches to the while loop's exit label, which is where
 * the case's own bra to the end of the switch sits, and a break would have
 * been resolved straight to the end of the switch instead.
 */
#include "portab.h"
#include "catclik.h"
#include "commons.h"
#include "coords.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "fixmenu.h"
#include "fldbutn.h"
#include "hilite.h"
#include "mouclik.h"
#include "numtnk.h"
#include "setcat.h"
#include "simclik.h"
#include "simscrl.h"
#include "simset.h"
#include "slider.h"
#include "stdlib.h"
#include "tnkpane.h"
#include "unscale.h"

VOID simclik(code, y, x)
WORD code;
WORD y;
WORD x;
{
	WORD	dy;
	WORD	dx;
	WORD	sel;
	WORD	old;
	WORD	kbd;
	WORD	top;
	WORD	ntop;

	if (code >= 128) {
		code &= 127;
		kbd = -1;
	} else
		kbd = 0;
	switch (code) {
	case SS_TANKS:
		unscale(AT(57), AT(8), y, x, &dy, &dx);
		if ((&simcpu.tanknam[1])[dy / 4 + othtop][0] != 0) {
			old = curlist;
			if (curlist == SS_TANKS && cursel >= othtop
			    && cursel < othtop + SS_NROWS)
				hilite(AT(57) + (cursel - othtop) * CHR,
				    AT(10),
				    52);
			else {
				curlist = SS_TANKS;
				DLItem(SS_SELECT, DA_TEXT, "De-Select");
				setcat(SS_OTHERS);
				edcurs(0);
			}
			sel = (dy >> CHRSH) + othtop;
			if (cursel == sel && old == SS_TANKS)
				fldbutn(SS_SELECT);
			else {
				cursel = sel;
				hilite(AT(57) + (cursel - othtop) * CHR,
				    AT(10),
				    52);
			}
			while (!mouclik(&y, &x) && !kbd) {
				unscale(AT(57), AT(8), y, x, &dy, &dx);
				sel = (dy >> CHRSH) + othtop;
				top = othtop;
				if (dy < 0) {
					simscrl(SS_TANKS, SL_BACK);
					sel = othtop;
				} else if (dy > 16) {
					simscrl(SS_TANKS, SL_FWD);
					sel = othtop + SS_NROWS - 1;
				}
				ntop = othtop;
				othtop = top;
				DLItem(SS_SCROLL, DA_VALUE, ntop);
				sel = min(sel, numtnk() - 1);
				if (sel != cursel) {
					if (cursel >= othtop &&
					    cursel < othtop + SS_NROWS)
						hilite(AT(57) +
						    (cursel - othtop) * CHR,
						    AT(10), 52);
					cursel = sel;
					hilite(AT(57)
					    + (cursel - othtop) * CHR,
					    AT(10), 52);
				}
			}
		}
		break;
	case SS_FILES:
		if (curlist != SS_FILES) {
			curlist = SS_FILES;
			DLItem(SS_SELECT, DA_TEXT, "Select");
			edcurs((BYTE) -1);
			hilite(AT(57) + (cursel - othtop) * CHR, AT(10), 52);
		}
		if (y != -1)
			catclik(code, y, x);
		break;
	}
	fixmenu();
}
