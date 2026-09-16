/*
 * SIMCLIK.C - the two tank lists of the simulation-setup screen, at 0x25320.
 *
 * One function, 854 bytes, one link a6 frame and no tail gap.  It is a dialog
 * item handler, not a screen dispatcher: the screen at 0x24baa hangs it on
 * item 6 with DLItem(6, 34, simclik) at 0x24d46, and names it again as the
 * handler of the item-12 region (8057, 8008, 20, 62) in the dlgadd at
 * 0x24dce.  Item 6 is the tank catalog's list pane, built by 0x14cc4 from
 * base item 3; item 12 is the "Other Tanks" pane, five lines of nine-byte
 * names from othname[othtop..] drawn four scan lines apart from y 8057.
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
 *
 * The empty-slot test is an if around the whole arm rather than an early
 * break: the original branches to the while loop's exit label, which is where
 * the case's own bra to the end of the switch sits, and a break would have
 * been resolved straight to the end of the switch instead.
 */
#include "portab.h"

EXTERN VOID unscale();			/* 0x2c002 */
EXTERN VOID DLItem();			/* 0x0d890 */
EXTERN VOID hilite();			/* 0x23a28 */
EXTERN VOID setcat();			/* 0x2596e */
EXTERN VOID edcurs();			/* 0x14f4e */
EXTERN VOID fldbutn();			/* 0x25676 -- fldbutn.c */
EXTERN VOID simscrl();			/* 0x2524e */
EXTERN WORD numtnk();			/* 0x252e6 */
EXTERN VOID catclik();			/* 0x1493e */
EXTERN VOID fixmenu();			/* 0x25d52 */
EXTERN WORD min();			/* 0x30840 */
EXTERN BYTE mouclik();			/* 0x2ba7e */

EXTERN WORD curlist;			/* 0x390c6 */
EXTERN WORD cursel;			/* 0x390c8 */
EXTERN WORD othtop;			/* 0x36fb8 */
EXTERN BYTE othname[][9];			/* 0x38f9d */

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
	case 12:
		unscale(8057, 8008, y, x, &dy, &dx);
		if (othname[dy / 4 + othtop][0] != 0) {
			old = curlist;
			if (curlist == 12 && cursel >= othtop && cursel < othtop + 5)
				hilite(8057 + (cursel - othtop) * 4, 8010, 52);
			else {
				curlist = 12;
				DLItem(7, 39, "De-Select");
				setcat(10);
				edcurs(0);
			}
			sel = (dy >> 2) + othtop;
			if (cursel == sel && old == 12)
				fldbutn(7);
			else {
				cursel = sel;
				hilite(8057 + (cursel - othtop) * 4, 8010, 52);
			}
			while (!mouclik(&y, &x) && !kbd) {
				unscale(8057, 8008, y, x, &dy, &dx);
				sel = (dy >> 2) + othtop;
				top = othtop;
				if (dy < 0) {
					simscrl(12, -1);
					sel = othtop;
				} else if (dy > 16) {
					simscrl(12, 1);
					sel = othtop + 5 - 1;
				}
				ntop = othtop;
				othtop = top;
				DLItem(13, 32, ntop);
				sel = min(sel, numtnk() - 1);
				if (sel != cursel) {
					if (cursel >= othtop && cursel < othtop + 5)
						hilite(8057 + (cursel - othtop) * 4, 8010, 52);
					cursel = sel;
					hilite(8057 + (cursel - othtop) * 4, 8010, 52);
				}
			}
		}
		break;
	case 6:
		if (curlist != 6) {
			curlist = 6;
			DLItem(7, 39, "Select");
			edcurs((BYTE) -1);
			hilite(8057 + (cursel - othtop) * 4, 8010, 52);
		}
		if (y != -1)
			catclik(code, y, x);
		break;
	}
	fixmenu();
}
