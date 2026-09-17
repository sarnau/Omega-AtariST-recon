/*
 * DLGPROC.C - the dialog item frame and the base item procedure, at
 * 0x0bfa6..0x0c48a (1252 bytes), and 118 bytes of .data at 0x31fa6: the
 * item-type procedure table dlgtype (28) and dlgproc's jump table (90).
 *
 *   0x0bfa6  dlgbox   382  draw an item: its image (di_img, or the caller's
 *                          style + a state offset) and its label via prntat
 *   0x0c124  dlgproc  870  the base item procedure every type falls back on
 *
 * dlgproc's messages: 1 mark for redraw (di_flag bit 7); 3 press -- track
 * the mouse, highlighting with 19/27 and hit-testing with 2, and return
 * whether it was released inside; 4 run di_call(index); 5 key -- does it
 * match either of the item's two key bytes (keymatch); 16..22 set and 24..27,
 * 30 clear a di_flag bit; 32..44 set a field (43 picks the type procedure
 * from dlgtype[v-1]).  A set that changes something clears bit 7.
 * The value is one word for most tags and a long for 34, 35, 39 and 44,
 * so it is a union over the argument words.
 *
 * The switch is dense: c068 -T's clamp-and-word jump table.  The empty
 * `default:' puts the default's label after case 44's break, which as68 -D
 * then keeps word-sized.
 *
 * NAMES.  dlgproc is edarea.c's; dlgbox, dlgtype, dlgbase, dlgbtn, dlgradg,
 * dlgradio, dlgchk, dlgarea and di_var/di_img/di_color are the dialog
 * modules' (dlgbtn.c, dlgradio.c); keymatch 0xbeec is varproc.c's and
 * txtitem 0xd046 / kbditem 0xd0f2 are dlglist.c's, each its defining module.
 *
 * THE DIALOG FILE.  This file opens .data with dlgtype, and it concatenates
 * byte-identically with dlgbtn.c above it -- text and all 182 data bytes
 * through dlgradg's jump table -- under the union of their flags.  With
 * dlgbtn.c's note on the .data order, the dialog source very likely runs
 * from 0x0bfa6 through dlgadd; registered in pieces for now.
 *
 * FLAGS: c068 -s -c -T; c168 region base plus -Q -W -7 -U -@leftsh -@andneg
 * -@eqopnr; as68 -j -k -q -r -m -g -D; optimize -r -x -a.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "dialog.h"
#include "dlgbtn.h"
#include "dlglist.h"
#include "dlgproc.h"
#include "dlgradio.h"
#include "msinput.h"
#include "prntat.h"
#include "scalrel.h"
#include "tdraw.h"
#include "txtprnt.h"
#include "varproc.h"

WORD (*dlgtype[])() = {
	dlgbtn, dlgradg, dlgradio, dlgchk, dlgarea, txtitem, kbditem
};

VOID dlgbox(item, shape)
struct dlgitem *item;
WORD shape;
{
	WORD	py;
	WORD	px;
	WORD	base;
	WORD	ink;

	item->di_flag |= DF_DRAWN;
	if (item->di_flag & DF_HIDDEN) {
		return;
	}
	if (item->di_flag & DF_DISABLED)
		base = IMG_DIM;
	else {
		base = (item->di_flag & DF_HILITE) ? IMG_LIT : 0;
		if (item->di_flag & DF_ON)
			base += IMG_ON;
	}
	if (item->di_img >= 0)
		Tdraw(item->di_y, item->di_x,
		    item->di_img ? IMG_SET(item->di_img) : TG_ALWAYS,
		    (item->di_img ? IMG_NUM(item->di_img) : shape) + base);
	if (item->di_text) {
		if (item->di_flag & DF_DISABLED) {
			if (item->di_color)
				ink = INK(9, 0) | (item->di_color & INK_BG);
			else
				ink = INK_DIMMED;
		} else {
			if (item->di_color)
				ink = item->di_color;
			else
				ink = TX_INVERSE;
		}
		scalrel(item->di_y, item->di_x, 0, HALVES(6), &py, &px);
		prntat(py, px, ink, item->di_text);
	}
}

WORD dlgproc(item, msg, v)
struct dlgitem *item;
WORD msg;
union {
	struct { WORD hi, lo; } w;
	LONG l;
} v;
{
	WORD	my;
	WORD	mx;
	BYTE	old;
	BYTE	hl;
	BYTE	up;
	BYTE	in;

	switch (msg) {
	case DM_DRAW:
		item->di_flag |= DF_DRAWN;
		break;
	case DM_PRESS:
		hl = (BYTE) -1;
		(*item->di_proc)(item, DS_HILITE);
		(*item->di_proc)(item, DM_DRAW);
		(*item->di_proc)(item, DM_HOLD);
		do {
			up = msclick(&my, &mx);
			in = (*item->di_proc)(item, DM_HIT, my, mx)
			    ? (BYTE) -1 : 0;
			if (hl != in) {
				hl = in;
				(*item->di_proc)(item,
				    hl ? DS_HILITE : DC_HILITE);
				(*item->di_proc)(item, DM_DRAW);
			}
			if (hl && !up)
				(*item->di_proc)(item, DM_HOLD);
		} while (!up);
		(*item->di_proc)(item, DC_HILITE);
		return (hl);
	case DM_KEY:
		if (item->di_flag & (DF_DISABLED | DF_HIDDEN))
			return (0);
		return (keymatch(item->di_29, v.w.hi) || keymatch(item->di_30, v.w.hi));
	case DM_RUN:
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
		old = item->di_flag;
		item->di_flag |= 1 << (msg - DS_BASE);
		if (item->di_flag != old)
			item->di_flag &= ~DF_DRAWN;
		break;
	case DC_DISABLED:
	case DC_HIDDEN:
	case DC_ON:
	case DC_HILITE:
	case DC_ALT:
		old = item->di_flag;
		item->di_flag &= ~(1 << (msg - DC_BASE));
		if (item->di_flag != old)
			item->di_flag &= ~DF_DRAWN;
		break;
	case DA_KEY:
		item->di_29 = v.w.hi;
		break;
	case DA_KEY2:
		item->di_30 = v.w.hi;
		break;
	case DA_CALL:
		item->di_call = v.l;
		break;
	case DA_VAR:
		item->di_var = v.l;
		break;
	case DA_W:
		item->di_w = v.w.hi;
		break;
	case DA_IMG:
		if (item->di_img != v.w.hi) {
			item->di_img = v.w.hi;
			item->di_flag &= ~DF_DRAWN;
		}
		break;
	case DA_COLOR:
		if (item->di_color != v.w.hi) {
			item->di_color = v.w.hi;
			item->di_flag &= ~DF_DRAWN;
		}
		break;
	case DA_TEXT:
		item->di_text = v.l;
		item->di_flag &= ~DF_DRAWN;
		break;
	case DA_POS:
		item->di_y = v.w.hi;
		item->di_x = v.w.lo;
		item->di_flag &= ~DF_DRAWN;
		break;
	case DA_CURSOR:
		item->di_cursor = v.w.hi;
		break;
	case DA_H:
		item->di_h = v.w.hi;
		break;
	case DA_TYPE:
		item->di_proc = dlgtype[v.w.hi - 1];
		break;
	case DA_PROC:
		item->di_proc = v.l;
		break;
	default:
		;
	}
	return (0);
}
