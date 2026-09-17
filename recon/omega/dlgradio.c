/*
 * DLGRADIO.C - three dialog item procedures, at 0x0ca56..0x0d046 (1520 bytes).
 *
 *   0x0ca56  dlgradio  536  a radio button: frame style 16, hit test on its
 *                           image (Trect) or its label box, press selects it
 *                           through its group (message 4 to dlgradg)
 *   0x0cc6e  dlgchk    390  a check box: frame style 21, toggles di_flag bit
 *                           4 and mirrors it into *di_var; 18 sets, 26 clears
 *   0x0cdf4  dlgarea   594  a click area: hit test over di_h by di_w, tracks
 *                           the mouse with -2/-3/-4 callbacks
 *
 * All three are entries 2, 3 and 4 of the item-type procedure table at
 * 0x31fa6 (0xc48a, 0xc8f6, 0xca56, 0xcc6e, 0xcdf4, 0xd046, 0xd0f2).
 * Unknown messages go to dlgproc.  A radio button finds its group by walking
 * back to the item whose type procedure is dlgtype[1], dlgradg in dlgbtn.c.
 *
 * COINED: dlgradio, dlgchk, dlgarea, dlgbox (0xbfa6),
 * dlgtype (0x31fa6), dlgbase (0x390d6, the item array), and the struct
 * dlgitem fields beyond edarea.c's.
 *
 * -@ANDNEG is new: `di_flag &= ~128' on a char.  canon masked a constant below
 * -128 to 127, giving andi.b #$7f where the original has #$ff7f -- a shape at
 * eight more sites in the image.  Forced on for every committed module, it
 * changes none.
 *
 * FLAGS: c068 -s -j -c -Z; c168 base + -Q -W -J -7 -6 -@andneg;
 * as68 -j -k -q -r -m -g -x; optimize -r -x -a.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "dialog.h"
#include "dlgbtn.h"
#include "dlgproc.h"
#include "dlgradio.h"
#include "keyget.h"
#include "msinput.h"
#include "scalrel.h"
#include "string.h"
#include "trect.h"
#include "unscale.h"

WORD dlgradio(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	struct dlgitem *p;
	WORD	r;
	WORD	c;
	WORD	r2;
	WORD	c2;
	WORD	n;

	switch (action) {
	case DM_DRAW:
		dlgbox(item, IMG_RADIO);
		break;
	case DM_HIT:
		if (item->di_flag & (DF_DISABLED | DF_HIDDEN))
			return (0);
		if (item->di_img) {
			Trect(item->di_y, item->di_x, IMG_SET(item->di_img),
			      IMG_NUM(item->di_img), &r, &c, &r2, &c2);
			if (r <= y && y < r2 && c <= x && x < c2)
				return ((BYTE) -1);
		}
		scalexy(item->di_y, item->di_x, &r, &c);
		if (y < r || x < c)
			return (0);
		if (item->di_text)
			n = strlen(item->di_text);
		else
			n = 0;
		scalrel(r, c, HALVES(4),
		    HALVES(8) + ((n + item->di_h) << CHRSH),
		    &r, &c);
		return (y < r && x < c);
	case DM_RUN:
		for (n = 0, p = item; p->di_proc != dlgtype[DI_RADIOGRP - 1];
		     p--)
			n++;
		dlgradg(p, DM_RUN, n);
		if (item->di_call)
			(*item->di_call)((WORD) (item - dlgbase));
		break;
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}

WORD dlgchk(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	switch (action) {
	case DM_INIT:
		if (item->di_var)
			dlgchk(item, *item->di_var ? DS_ON : DC_ON);
		break;
	case DM_DRAW:
		dlgbox(item, IMG_CHECK);
		break;
	case DM_HIT:
		return (dlgradio(item, DM_HIT, y, x));
	case DM_RUN:
		item->di_flag ^= DF_ON;
		item->di_flag &= ~DF_DRAWN;
		if (item->di_var)
			*item->di_var = (item->di_flag & DF_ON) ? 1 : 0;
		if (item->di_call)
			(*item->di_call)((WORD) (item - dlgbase));
		break;
	case DS_ON:
		item->di_flag |= DF_ON;
		item->di_flag &= ~DF_DRAWN;
		if (item->di_var)
			*item->di_var = 1;
		break;
	case DC_ON:
		item->di_flag &= ~(DF_ON | DF_DRAWN);
		if (item->di_var)
			*item->di_var = 0;
		break;
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}

WORD dlgarea(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	WORD	r;
	WORD	c;
	WORD	sel;
	WORD	hit;
	BYTE	on;
	BYTE	now;

	switch (action) {
	case DM_HIT:
		if (item->di_flag & (DF_DISABLED | DF_HIDDEN))
			return (0);
		unscale(item->di_y, item->di_x, y, x, &r, &c);
		if (r >= 0 && r < item->di_h && c >= 0 && c < item->di_w) {
			if ((item->di_flag & DF_ALT) && item->di_call &&
			    !(*item->di_call)(AM_HIT, y, x)) {
				break;
			}
			return ((BYTE) -1);
		}
		break;
	case DM_PRESS:
		if (!(item->di_flag & DF_ALT))
			return ((BYTE) -1);
		on = 0;
		r = y;
		c = x;
		sel = -1;
		do {
			if (item->di_call) {
				hit = (*item->di_call)(AM_HIT, r, c);
				if (sel < 0)
					sel = hit;
				now = (hit == sel) ? (BYTE) -1 : 0;
			} else
				now = dlgarea(item, 2, r, c) ? (BYTE) -1 : 0;
			if (on != now) {
				if (item->di_call)
					(*item->di_call)(AM_MARK, sel,
					    (WORD) on);
				on = now;
			}
		} while (!msclick(&r, &c));
		if (on && item->di_call)
			(*item->di_call)(AM_RUN, sel);
		return (on);
	case DM_RUN:
		if (item->di_call)
			(*item->di_call)((WORD) (item - dlgbase), y, x);
		break;
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}
