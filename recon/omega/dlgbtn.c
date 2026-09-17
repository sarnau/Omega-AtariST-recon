/*
 * DLGBTN.C - two dialog item procedures, at 0x0c48a..0x0ca56 (1484 bytes),
 * and the 64-byte jump table of dlgradg's switch at .data 0x3201c.
 *
 *   0x0c48a  dlgbtn   1132  a push button: draw, hit test, press, auto-repeat
 *   0x0c8f6  dlgradg   352  a radio group: selection and fan-out to children
 *
 * Both are slots 0 and 1 of the item-procedure table at 0x31fa6 (c48a, c8f6,
 * ca56, cc6e, cdf4, d046, d0f2) that dlgproc (at 0xc442) and dlgadd (at 0xd28a) index.
 * Items are 32 bytes in the array dlgbase points at; a procedure gets its
 * index as item - dlgbase.
 *
 * dlgbtn.  1 draws: Tdraw the tile (di_img, high bits the set, low 7 the
 * frame, +1 highlighted when di_flag & 9), then the label centred on the
 * tile's width unless di_flag & 0x40, in colour di_color / di_h, with a
 * one-pixel shift on a 300-line screen.  2 is the hit test against Trect.
 * 3 presses via dlgproc and, for di_flag & 4, arms btntime; 7 (idle) calls
 * di_call every 12 ticks while it is held; 4 disarms it.
 *
 * dlgradg.  0 selects *di_var (or 1); 4 moves the selection: message 26 to
 * the old child, 18 to the new, di_w and *di_var updated, di_call called.
 * Messages 16..22, 24..27 and 30 go to children 1..di_h, then to dlgproc.
 *
 * COINED: dlgbtn, dlgradg, btntime (0x36a86, the auto-repeat deadline).
 * dlgradio, dlgbase and the struct dlgitem field names are dlgradio.c's.
 *
 * THE DIALOG FILE.  The .data runs: the item-procedure table dlgtype at
 * 0x31fa6, dlgproc's jump table at 0x31fc2, this file's at 0x3201c, then
 * dlgadd's "To many dialog items".  A table is emitted where it is defined,
 * so the dialog source very likely opens with dlgtype and holds dlgproc,
 * these procedures and dlgadd together.  Registered in pieces until the
 * rest lands.
 *
 * FLAGS: c068 -s -T -j; c168 region base plus -Q -J -K -7 -@bopvh -@leftsh
 * (NEW: -q keeps a constant left operand first against a call-free shift or
 * and, 4000 + (c2 >> 1) and 9 | di_color & 0xf0); as68 -j -k -q -r -m -g -x -D.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "dialog.h"
#include "dlgbtn.h"
#include "dlgproc.h"
#include "dlgradio.h"
#include "keyget.h"
#include "prntat.h"
#include "scalrel.h"
#include "scrsize.h"
#include "string.h"
#include "tdraw.h"
#include "timrd.h"
#include "trect.h"
#include "txtprnt.h"
#include "unscale.h"

/*
 * This file's own bss (c068 -G), in the image's order: 0x36782..0x36a8c.
 */
struct dlgitem dlgitems[24];	/* 0x36782 -- dlglist.c's name */
WORD ndlg;			/* 0x36a82 */
BYTE dlglive;			/* 0x36a84 */
LONG btntime;			/* 0x36a86 */
BYTE dlgdrwn;			/* 0x36a8a */

WORD dlgbtn(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	WORD	r;
	WORD	c;
	WORD	r2;
	WORD	c2;
	WORD	hl;

	switch (action) {
	case DM_DRAW:
		item->di_flag |= DF_DRAWN;
		if (item->di_flag & DF_HIDDEN)
			return (0);
		if (item->di_flag & (DF_DISABLED | DF_HILITE))
			hl = 1;
		else
			hl = 0;
		if (item->di_img >= 0)
			Tdraw(item->di_y, item->di_x,
			    item->di_img ? IMG_SET(item->di_img) : TG_ALWAYS,
			    (item->di_img ? IMG_NUM(item->di_img) : IMG_BUTTON)
			    + hl);
		if (item->di_text) {
			if ((item->di_flag & DF_ALT) || item->di_img < 0)
				c = item->di_x;
			else {
				Trect(item->di_y, item->di_x,
				    item->di_img ? IMG_SET(item->di_img)
				    : TG_ALWAYS,
				    item->di_img ? IMG_NUM(item->di_img)
				    : IMG_BUTTON,
				    &r, &c, &r2, &c2);
				unscale(AT(0), AT(0), r, c, &r, &c);
				unscale(AT(r), AT(c), r2, c2, &r2, &c2);
				scalrel(0, AT(c), 0,
				    HALVES(0) + (c2 >> 1) - strlen(item->di_text) * 2,
				    &r, &c);
			}
			scalexy(item->di_y, c, &r, &c);
			if (item->di_flag & DF_DISABLED) {
				if (item->di_color) {
					if (item->di_h)
						c2 = item->di_h;
					else
						c2 = INK(CLR_GREY, CLR_BLACK)
						    | item->di_color & INK_BG;
				} else
					c2 = INK_DIMMED;
			} else {
				if (item->di_color)
					c2 = item->di_color;
				else
					c2 = TX_INVERSE;
			}
			if (hl) {
				if (scrhigh() >= 300)
					hl = 2;
			}
			prntat(r + hl, c, c2, item->di_text);
		}
		break;
	case DM_HIT:
		if (item->di_flag & (DF_DISABLED | DF_HIDDEN))
			return (0);
		Trect(item->di_y, item->di_x,
		    item->di_img ? IMG_SET(item->di_img) : TG_ALWAYS,
		    item->di_img ? IMG_NUM(item->di_img) : IMG_BUTTON,
		    &r, &c, &r2, &c2);
		return (r <= y && y < r2 && c <= x && x < c2);
	case DM_PRESS:
		if (item->di_flag & DF_ON)
			btntime = timrd();
		if (!(r = dlgproc(item, action, y, x)))
			btntime = 0;
		return (r);
	case DM_HOLD:
		if (btntime && btntime <= timrd()) {
			btntime = timrd() + 12;
			if (item->di_call)
				(*item->di_call)((WORD) (item - dlgbase));
		}
		break;
	case DM_RUN:
		if (btntime) {
			btntime = 0;
			break;
		}
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}

WORD dlgradg(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	WORD	i;

	switch (action) {
	case DM_INIT:
		if (item->di_var)
			i = *item->di_var;
		else
			i = 1;
		dlgradg(item, DM_RUN, i);
		break;
	case DM_RUN:
		if (y != item->di_w) {
			if (item->di_w)
				dlgradio(&item[item->di_w], 26);
			item->di_w = y;
			if (item->di_var)
				*item->di_var = y;
		}
		if (y)
			dlgradio(&item[y], 18);
		if (item->di_call)
			(*item->di_call)((WORD) (item - dlgbase));
		break;
	case DS_DISABLED:
	case DS_HIDDEN:
	case DS_ON:
	case DS_HILITE:
	case DS_EXIT:
	case DS_CLOSE:
	case DS_ALT:
	case DC_DISABLED:
	case DC_HIDDEN:
	case DC_ON:
	case DC_HILITE:
	case DC_ALT:
		for (i = 1; i <= item->di_h; i++)
			dlgradio(&item[i], action);
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}
