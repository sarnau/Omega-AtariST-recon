/*
 * MNUPROC.C - the pop-up menu dialog item, at 0x270ac..0x27444 (920 bytes).
 *
 * One function, a single link a6 frame and no tail gap, between teamkey.c
 * (0x26fe6) and sldpos.c (0x27444).  tnkpane.c names it and is its only
 * user: the path and drive pop-ups of the file list pane
 * (`dlgadd(8, mnuproc, 35, dskmenu, 40, y, x, ...)', the longwords at
 * 0x14d74 and 0x14da6).  mnukey.c, mnudraw.c and mnuwid.c already describe
 * it as the procedure that "adopts" a menu descriptor.
 *
 * It is an item-type procedure in the shape of dlgradio.c's: the item, the
 * message, and two message arguments; unknown messages go to dlgproc.  The
 * item's +8 is the MENU it shows, di_w (+24) the selected entry (one-based)
 * and di_h (+22) the least width.
 *
 *    0  set up: mark the menu as a pop-up (md_flags bit 2), clamp the
 *       selection to 1..count -- mnuget(md, 0, 36) is the entry count, as
 *       in mnubar.c -- and hang the menu so the selected line sits on the
 *       item: y - (sel - 1) * pitch, the pitch being 5 for a raised menu
 *       (bit 4) and 4 otherwise.
 *    1  draw: the selected entry alone, through mnuline(), with an empty
 *       line for a null format; the width is mnuwid()'s but at least di_h.
 *    2  hit test on the one line, in logical units.
 *    3  press: save the screen, drop the whole menu, track until the button
 *       comes up, restore; a pick becomes the selection and answers TRUE.
 *    4  selected: re-hang the menu and call di_call(item index, selection).
 *    5  a key: mnukey(); a match becomes the selection.
 *   36  set the selection to y (tnkpane's DLItem(fsitem + 1, 36, drive)).
 *
 * The empty while in 3 is the nop at 0x272b0, as in mnurun.c.
 *
 * NAMES.  mnuproc is tnkpane.c's; MENU/MITEM are mnudraw.c's, struct
 * dlgitem and dlgbase dlgradio.c's (+8, di_var there, is the menu here).
 *
 * Flags: c068 -j -Z (the default is reached by jmp; the chain opens with
 * cmp #0).  c168: -W, -M (the tst.w d0 after r = mnutrak()), -J, -7,
 * -@andneg (andi.b #$ff7f), -@relvh, -@relpchr (cmpi.w #1,24(a0) in
 * place), -@rightvh with -@rightnr (the pitch product goes first, its ?: in
 * d0), and -@rightsc, NEW: -@rightvh must not take a pointer's scaled
 * subscript first -- `md->md_item + item->di_w - 1' loads md_item first.
 * as68 -x.  NOT -@right: `c < md->md_wid << 2' keeps c first.
 */
#include "portab.h"

EXTERN WORD dlgproc();			/* 0xc124 -- the default item procedure */
EXTERN VOID mnudraw();			/* 0x22954 -- paint the menu */
EXTERN WORD mnutrak();			/* 0x22d6a -- track the press, -1 while busy */
EXTERN WORD mnuwid();			/* 0x22f64 -- lay the items out, width to +18 */
EXTERN WORD mnukey();			/* 0x23064 -- match a stroke to an item */
EXTERN WORD mnuget();			/* 0x23348 -- one attribute of a menu */
EXTERN VOID mnuline();			/* 0x23474 -- draw one menu line */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID scrcopy();			/* 0x29e16 */
EXTERN VOID unscale();			/* 0x2c002 -- pixels to logical units */
EXTERN VOID sprintf();			/* 0x300e4 */

typedef struct {
	LONG	mi_fmt;				/* printf format for the line, 0 for a gap */
	WORD	mi_val;				/* its one argument */
	BYTE	mi_key;				/* keyboard equivalent, 0 for none */
	BYTE	mi_flag;			/* 0x02: not a real entry */
} MITEM;

typedef struct {
	LONG	md_titl;			/* the menu bar caption */
	MITEM	*md_item;			/* the entry array */
	WORD	md_y;				/* where the menu is placed */
	WORD	md_x;
	BYTE	md_nitem;			/* how many entries */
	BYTE	md_flags;			/* 0x04 pop-up, 0x08 shift, 0x10 raised */
	WORD	md_mark;			/* the two-column mark gutter */
	WORD	md_top;				/* the first item's row, for mnuhit() */
	WORD	md_wid;				/* the width mnuwid() cached */
} MENU;

struct dlgitem {
	LONG	di_proc;		/* +0 */
	WORD	(*di_call)();		/* +4 */
	MENU	*di_menu;		/* +8 */
	BYTE	*di_text;		/* +12 */
	WORD	di_y;			/* +16 */
	WORD	di_x;			/* +18 */
	WORD	di_20;
	WORD	di_h;			/* +22, the least width */
	WORD	di_w;			/* +24, the selected entry */
	WORD	di_img;			/* +26 */
	BYTE	di_flag;		/* +28 */
	BYTE	di_pad[3];
};

EXTERN struct dlgitem *dlgbase;		/* 0x390d6 -- the item array */

WORD mnuproc(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	MENU	*md;
	MITEM	*mi;
	WORD	r;
	WORD	c;
	BYTE	buf[42];

	md = item->di_menu;
	switch (action) {
	case 0:
		md->md_flags |= 4;
		if (item->di_w < 1 || item->di_w > mnuget(md, 0, 36))
			item->di_w = 1;
		md->md_y = item->di_y - (item->di_w - 1) *
		    ((md->md_flags & 16) ? 5 : 4);
		md->md_x = item->di_x;
		break;
	case 1:
		item->di_flag |= 128;
		mi = md->md_item + item->di_w - 1;
		if (mi->mi_fmt)
			sprintf(buf, mi->mi_fmt, mi->mi_val);
		else
			buf[0] = 0;
		if (mnuwid(md) < item->di_h)
			md->md_wid = item->di_h;
		mnuline(item->di_y, item->di_x, md->md_wid, buf, mi->mi_key,
			mi->mi_flag, md->md_mark, md->md_flags);
		break;
	case 2:
		unscale(item->di_y, item->di_x, y, x, &r, &c);
		return (r >= 0 && r < ((md->md_flags & 16) ? 5 : 4) && c >= 0 &&
			c < md->md_wid << 2);
	case 3:
		scrcopy();
		mnudraw(md);
		while ((r = mnutrak(md)) < 0)
			;
		scrflip();
		if (r > 0) {
			item->di_w = r;
			return ((BYTE) -1);
		}
		break;
	case 4:
		md->md_y = item->di_y - (item->di_w - 1) *
		    ((md->md_flags & 16) ? 5 : 4);
		if (item->di_call)
			(*item->di_call)((WORD) (item - dlgbase), item->di_w);
		item->di_flag &= ~128;
		break;
	case 5:
		r = mnukey(md, y);
		if (r > 0)
			item->di_w = r;
		return (r > 0);
	case 36:
		item->di_w = y;
		md->md_y = item->di_y - (item->di_w - 1) *
		    ((md->md_flags & 16) ? 5 : 4);
		item->di_flag &= ~128;
		break;
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}
