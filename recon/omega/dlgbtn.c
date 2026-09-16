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

EXTERN WORD dlgproc();			/* 0xc124 */
EXTERN WORD dlgradio();			/* 0xca56 */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID Trect();			/* 0x1764e */
EXTERN WORD scrhigh();			/* 0x2a01c */
EXTERN LONG timrd();			/* 0x2b094 */
EXTERN VOID scalexy();			/* 0x2be24 */
EXTERN VOID unscale();			/* 0x2c002 */
EXTERN VOID scalrel();			/* 0x2c0ba */
EXTERN WORD strlen();			/* 0x2fd64 */

struct dlgitem {
	LONG	di_proc;
	WORD	(*di_call)();		/* +4 */
	WORD	*di_var;		/* +8 */
	BYTE	*di_text;		/* +12 */
	WORD	di_y;			/* +16 */
	WORD	di_x;			/* +18 */
	WORD	di_20;
	WORD	di_h;			/* +22 */
	WORD	di_w;			/* +24 */
	WORD	di_img;		/* +26 */
	BYTE	di_flag;		/* +28 */
	BYTE	di_29;
	BYTE	di_30;
	BYTE	di_color;		/* +31 */
};

EXTERN struct dlgitem *dlgbase;		/* 0x390d6 */

/*
 * This file's own bss (c068 -G), in the image's order: 0x36782..0x36a8c.
 */
struct dlgitem dlgitems[24];	/* 0x36782 -- dlglist.c's name */
WORD ndlg;			/* 0x36a82 */
BYTE dlglive;			/* 0x36a84 */
LONG btntime;			/* 0x36a86 */
BYTE dlgdrwn;			/* 0x36a8a */

WORD dlgradg();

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
	case 1:
		item->di_flag |= 0x80;
		if (item->di_flag & 2)
			return (0);
		if (item->di_flag & 9)
			hl = 1;
		else
			hl = 0;
		if (item->di_img >= 0)
			Tdraw(item->di_y, item->di_x,
			    item->di_img ? item->di_img >> 7 : 0,
			    (item->di_img ? item->di_img & 127 : 14) + hl);
		if (item->di_text) {
			if ((item->di_flag & 0x40) || item->di_img < 0)
				c = item->di_x;
			else {
				Trect(item->di_y, item->di_x,
				    item->di_img ? item->di_img >> 7 : 0,
				    item->di_img ? item->di_img & 127 : 14,
				    &r, &c, &r2, &c2);
				unscale(8000, 8000, r, c, &r, &c);
				unscale(8000 + r, 8000 + c, r2, c2, &r2, &c2);
				scalrel(0, 8000 + c, 0,
				    4000 + (c2 >> 1) - strlen(item->di_text) * 2,
				    &r, &c);
			}
			scalexy(item->di_y, c, &r, &c);
			if (item->di_flag & 1) {
				if (item->di_color) {
					if (item->di_h)
						c2 = item->di_h;
					else
						c2 = 9 | item->di_color & 0xf0;
				} else
					c2 = 25;
			} else {
				if (item->di_color)
					c2 = item->di_color;
				else
					c2 = -2;
			}
			if (hl) {
				if (scrhigh() >= 300)
					hl = 2;
			}
			prntat(r + hl, c, c2, item->di_text);
		}
		break;
	case 2:
		if (item->di_flag & 3)
			return (0);
		Trect(item->di_y, item->di_x,
		    item->di_img ? item->di_img >> 7 : 0,
		    item->di_img ? item->di_img & 127 : 14,
		    &r, &c, &r2, &c2);
		return (r <= y && y < r2 && c <= x && x < c2);
	case 3:
		if (item->di_flag & 4)
			btntime = timrd();
		if (!(r = dlgproc(item, action, y, x)))
			btntime = 0;
		return (r);
	case 7:
		if (btntime && btntime <= timrd()) {
			btntime = timrd() + 12;
			if (item->di_call)
				(*item->di_call)((WORD) (item - dlgbase));
		}
		break;
	case 4:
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
	case 0:
		if (item->di_var)
			i = *item->di_var;
		else
			i = 1;
		dlgradg(item, 4, i);
		break;
	case 4:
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
	case 16:
	case 17:
	case 18:
	case 19:
	case 20:
	case 21:
	case 22:
	case 24:
	case 25:
	case 26:
	case 27:
	case 30:
		for (i = 1; i <= item->di_h; i++)
			dlgradio(&item[i], action);
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}
