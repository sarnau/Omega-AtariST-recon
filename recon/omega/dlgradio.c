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

EXTERN VOID dlgbox();			/* 0xbfa6 */
EXTERN WORD dlgproc();			/* 0xc124 */
EXTERN WORD dlgradg();			/* 0xc8f6 */
EXTERN VOID Trect();			/* 0x1764e */
EXTERN BYTE msclick();			/* 0x1c98e */
EXTERN VOID scalexy();			/* 0x2be24 */
EXTERN VOID unscale();			/* 0x2c002 */
EXTERN VOID scalrel();			/* 0x2c0ba */
EXTERN WORD strlen();			/* 0x2fd64 */

EXTERN LONG dlgtype[];			/* 0x31fa6 */

struct dlgitem {
	LONG	di_proc;		/* +0 */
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
	BYTE	di_pad[3];
};

EXTERN struct dlgitem *dlgbase;		/* 0x390d6 */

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
	case 1:
		dlgbox(item, 16);
		break;
	case 2:
		if (item->di_flag & 3)
			return (0);
		if (item->di_img) {
			Trect(item->di_y, item->di_x, item->di_img >> 7,
			      item->di_img & 127, &r, &c, &r2, &c2);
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
		scalrel(r, c, 4004, 4008 + ((n + item->di_h) << 2), &r, &c);
		return (y < r && x < c);
	case 4:
		for (n = 0, p = item; p->di_proc != dlgtype[1]; p--)
			n++;
		dlgradg(p, 4, n);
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
	case 0:
		if (item->di_var)
			dlgchk(item, *item->di_var ? 18 : 26);
		break;
	case 1:
		dlgbox(item, 21);
		break;
	case 2:
		return (dlgradio(item, 2, y, x));
	case 4:
		item->di_flag ^= 4;
		item->di_flag &= ~128;
		if (item->di_var)
			*item->di_var = (item->di_flag & 4) ? 1 : 0;
		if (item->di_call)
			(*item->di_call)((WORD) (item - dlgbase));
		break;
	case 18:
		item->di_flag |= 4;
		item->di_flag &= ~128;
		if (item->di_var)
			*item->di_var = 1;
		break;
	case 26:
		item->di_flag &= ~132;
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
	case 2:
		if (item->di_flag & 3)
			return (0);
		unscale(item->di_y, item->di_x, y, x, &r, &c);
		if (r >= 0 && r < item->di_h && c >= 0 && c < item->di_w) {
			if ((item->di_flag & 64) && item->di_call &&
			    !(*item->di_call)(-2, y, x)) {
				break;
			}
			return ((BYTE) -1);
		}
		break;
	case 3:
		if (!(item->di_flag & 64))
			return ((BYTE) -1);
		on = 0;
		r = y;
		c = x;
		sel = -1;
		do {
			if (item->di_call) {
				hit = (*item->di_call)(-2, r, c);
				if (sel < 0)
					sel = hit;
				now = (hit == sel) ? (BYTE) -1 : 0;
			} else
				now = dlgarea(item, 2, r, c) ? (BYTE) -1 : 0;
			if (on != now) {
				if (item->di_call)
					(*item->di_call)(-3, sel, (WORD) on);
				on = now;
			}
		} while (!msclick(&r, &c));
		if (on && item->di_call)
			(*item->di_call)(-4, sel);
		return (on);
	case 4:
		if (item->di_call)
			(*item->di_call)((WORD) (item - dlgbase), y, x);
		break;
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}
