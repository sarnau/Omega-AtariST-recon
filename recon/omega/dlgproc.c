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

EXTERN WORD keymatch();			/* 0xbeec */
EXTERN WORD dlgbtn();			/* 0xc48a */
EXTERN WORD dlgradg();			/* 0xc8f6 */
EXTERN WORD dlgradio();			/* 0xca56 */
EXTERN WORD dlgchk();			/* 0xcc6e */
EXTERN WORD dlgarea();			/* 0xcdf4 */
EXTERN WORD txtitem();			/* 0xd046 */
EXTERN WORD kbditem();			/* 0xd0f2 */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN BYTE msclick();			/* 0x1c98e */
EXTERN VOID scalrel();			/* 0x2c0ba */

struct dlgitem {
	WORD	(*di_proc)();		/* +0 */
	WORD	(*di_call)();		/* +4 */
	WORD	*di_var;		/* +8 */
	BYTE	*di_text;		/* +12 */
	WORD	di_y;			/* +16 */
	WORD	di_x;			/* +18 */
	WORD	di_20;
	WORD	di_h;			/* +22 */
	WORD	di_w;			/* +24 */
	WORD	di_img;			/* +26 */
	BYTE	di_flag;		/* +28 */
	BYTE	di_29;		/* +29 */
	BYTE	di_30;		/* +30 */
	BYTE	di_color;			/* +31 */
};

EXTERN struct dlgitem *dlgbase;		/* 0x390d6 */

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

	item->di_flag |= 128;
	if (item->di_flag & 2) {
		return;
	}
	if (item->di_flag & 1)
		base = 2;
	else {
		base = (item->di_flag & 8) ? 3 : 0;
		if (item->di_flag & 4)
			base++;
	}
	if (item->di_img >= 0)
		Tdraw(item->di_y, item->di_x, item->di_img ? item->di_img >> 7 : 0,
		    (item->di_img ? item->di_img & 127 : shape) + base);
	if (item->di_text) {
		if (item->di_flag & 1) {
			if (item->di_color)
				ink = 9 | (item->di_color & 240);
			else
				ink = 25;
		} else {
			if (item->di_color)
				ink = item->di_color;
			else
				ink = -2;
		}
		scalrel(item->di_y, item->di_x, 0, 4006, &py, &px);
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
	case 1:
		item->di_flag |= 128;
		break;
	case 3:
		hl = (BYTE) -1;
		(*item->di_proc)(item, 19);
		(*item->di_proc)(item, 1);
		(*item->di_proc)(item, 7);
		do {
			up = msclick(&my, &mx);
			in = (*item->di_proc)(item, 2, my, mx) ? (BYTE) -1 : 0;
			if (hl != in) {
				hl = in;
				(*item->di_proc)(item, hl ? 19 : 27);
				(*item->di_proc)(item, 1);
			}
			if (hl && !up)
				(*item->di_proc)(item, 7);
		} while (!up);
		(*item->di_proc)(item, 27);
		return (hl);
	case 5:
		if (item->di_flag & 3)
			return (0);
		return (keymatch(item->di_29, v.w.hi) || keymatch(item->di_30, v.w.hi));
	case 4:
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
		old = item->di_flag;
		item->di_flag |= 1 << (msg - 16);
		if (item->di_flag != old)
			item->di_flag &= ~128;
		break;
	case 24:
	case 25:
	case 26:
	case 27:
	case 30:
		old = item->di_flag;
		item->di_flag &= ~(1 << (msg - 24));
		if (item->di_flag != old)
			item->di_flag &= ~128;
		break;
	case 32:
		item->di_29 = v.w.hi;
		break;
	case 33:
		item->di_30 = v.w.hi;
		break;
	case 34:
		item->di_call = v.l;
		break;
	case 35:
		item->di_var = v.l;
		break;
	case 36:
		item->di_w = v.w.hi;
		break;
	case 37:
		if (item->di_img != v.w.hi) {
			item->di_img = v.w.hi;
			item->di_flag &= ~128;
		}
		break;
	case 38:
		if (item->di_color != v.w.hi) {
			item->di_color = v.w.hi;
			item->di_flag &= ~128;
		}
		break;
	case 39:
		item->di_text = v.l;
		item->di_flag &= ~128;
		break;
	case 40:
		item->di_y = v.w.hi;
		item->di_x = v.w.lo;
		item->di_flag &= ~128;
		break;
	case 41:
		item->di_20 = v.w.hi;
		break;
	case 42:
		item->di_h = v.w.hi;
		break;
	case 43:
		item->di_proc = dlgtype[v.w.hi - 1];
		break;
	case 44:
		item->di_proc = v.l;
		break;
	default:
		;
	}
	return (0);
}
