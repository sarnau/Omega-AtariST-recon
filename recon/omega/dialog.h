/*
 * DIALOG.H - one dialog item, thirty-two bytes.
 *
 * dlgbtn.c defines the item array, dlgitems[24], and dlgbase (0x390d6,
 * commons.c) points at it.  dlglist.c's dlgadd fills items from its
 * argument list; dlgproc.c's dlgtype[] holds the item procedures that
 * di_proc points at.  A slider (slider.h) and a pop-up menu (mnuproc.c)
 * are views of the same thirty-two bytes.
 */
#ifndef DIALOG_H
#define DIALOG_H

#include "colours.h"

#define NDLGITEM	24		/* dlgitems[]: the most items a dialog has */

/*
 * The messages an item procedure takes, (*di_proc)(item, msg, ...).  The
 * tags below are messages too: DLItem() and dlgeach() pass them on, and
 * dlgproc() carries them out.
 */
#define DM_INIT		0		/* sync with the variable, before drawing */
#define DM_DRAW		1		/* draw the item */
#define DM_HIT		2		/* (y, x): is the point on it? */
#define DM_PRESS	3		/* track a press; true if released on it */
#define DM_RUN		4		/* it was chosen: call di_call */
#define DM_KEY		5		/* (key): is it the item's key? */
#define DM_END		6		/* the dialog is closing */
#define DM_HOLD		7		/* still held: a repeating button fires */

/*
 * An area item with DS_ALT leaves the hit test and the press to its
 * di_call, which gets the messages negated: (AM_HIT, y, x) answers the
 * part under the point, (AM_MARK, part, on) flips that part's highlight
 * and (AM_RUN, part) chooses it.
 */
#define AM_HIT		(-DM_HIT)
#define AM_MARK		(-DM_PRESS)
#define AM_RUN		(-DM_RUN)

/*
 * dlgadd()'s tags that open an item, in dlgtype[] order; DI_PROC takes the
 * procedure itself.  The values after the tag: DI_RADIOGRP (h), DI_AREA
 * (y, x, h, w), DI_KEY (call), DI_PROC (proc), the rest (y, x, text).
 */
#define DI_BUTTON	1		/* dlgbtn */
#define DI_RADIOGRP	2		/* dlgradg, heads the radio buttons after it */
#define DI_RADIO	3		/* dlgradio */
#define DI_CHECK	4		/* dlgchk, a check box */
#define DI_AREA		5		/* dlgarea, a plain click area */
#define DI_TEXT		6		/* txtitem, a label */
#define DI_KEY		7		/* kbditem, keys for its callback */
#define DI_PROC		8		/* an item with its own procedure */

/*
 * di_flag's bits.  DS_ tags set one (DS_BASE + bit), DC_ tags clear one
 * (DC_BASE + bit).
 */
#define DF_DISABLED	0x01		/* greyed, takes no clicks or keys */
#define DF_HIDDEN	0x02		/* not drawn, takes no clicks or keys */
#define DF_ON		0x04		/* ticked, chosen, or a repeating button */
#define DF_HILITE	0x08		/* drawn highlighted */
#define DF_EXIT		0x10		/* choosing it returns from dlgrun() */
#define DF_CLOSE	0x20		/* and ends the dialog */
#define DF_ALT		0x40		/* the item's variant: a button's label at
					   di_x, a list laid out across, a radio
					   button that calls on every change */
#define DF_DRAWN	0x80		/* drawn and unchanged since */

#define DS_BASE		16
#define DS_DISABLED	16
#define DS_HIDDEN	17
#define DS_ON		18
#define DS_HILITE	19
#define DS_EXIT		20
#define DS_CLOSE	21
#define DS_ALT		22

#define DC_BASE		24
#define DC_DISABLED	24
#define DC_HIDDEN	25
#define DC_ON		26
#define DC_HILITE	27
#define DC_ALT		30

/*
 * The field tags.  The base procedure stores the value; an item type that
 * knows better reads some of them its own way.
 */
#define DA_END		0		/* ends dlgadd()'s list */
#define DA_KEY		32		/* di_29, a key byte that chooses the item */
#define DA_VALUE	32		/* a list's or slider's position (tmlist) */
#define DA_KEY2		33		/* di_30, a second key byte */
#define DA_CALL		34		/* di_call, called when it is chosen */
#define DA_VAR		35		/* di_var, the variable it shows */
#define DA_W		36		/* di_w: an area's width, a list's range,
					   a pop-up's choice */
#define DA_IMG		37		/* di_img, its tile */
#define DA_COLOR	38		/* di_color, its text colour */
#define DA_TEXT		39		/* di_text, its label */
#define DA_POS		40		/* di_y and di_x */
#define DA_CURSOR	41		/* di_cursor, its mouse pointer */
#define DA_H		42		/* di_h: a height or a list's length */
#define DA_CHOSEN	42		/* a button's colour when disabled */
#define DA_MINW		42		/* a pop-up's least width (mnuproc) */
#define DA_PAD		42		/* a radio button's extra hit width */
#define DA_TYPE		43		/* the procedure dlgtype[v - 1] */
#define DA_PROC		44		/* the procedure itself */

/*
 * di_img, an item's tile: (set << 7) | n, or 0 for the type's own.
 * dlgbox() adds a state to the tile: IMG_ON, IMG_DIM or IMG_LIT (+ IMG_ON).
 */
#define IMG(set, n)	((set) << 7 | (n))
#define IMG_SET(i)	((i) >> 7)
#define IMG_NUM(i)	((i) & 127)
#define IMG_BUTTON	14		/* ALWAYS.TLB's wide button, 128 px */
#define IMG_RADIO	16		/* a radio button */
#define IMG_CHECK	21		/* a check box */
#define IMG_SHORT	42		/* the short button, 64 px */
#define IMG_ON		1		/* on, or a button pressed */
#define IMG_DIM		2		/* disabled */
#define IMG_LIT		3		/* highlighted */

/*
 * A scroll bar's tiles (tmlist, sldhit, slddraw), also in set 0.  An arrow
 * is drawn pressed as its tile + IMG_ON.  The thumb that runs across has
 * IMG_NPHASE phases, IMG_HTHUMB + IMG_PHASE(column), so that it can sit on
 * any column: the phase is the column's low bits.
 */
#define IMG_UP		26		/* the arrows */
#define IMG_DOWN	28
#define IMG_RIGHT	30
#define IMG_LEFT	32
#define IMG_VTHUMB	34		/* a bar that runs down: its thumb */
#define IMG_VTROUGH	38		/* and its trough */
#define IMG_HTHUMB	54		/* a bar that runs across */
#define IMG_HTROUGH	62
#define IMG_NPHASE	8
#define IMG_PHASE(c)	((c) & (IMG_NPHASE - 1))

/*
 * di_color, a label's colour: the glyph's colour in the low nibble and the
 * background's in the high one (plnmask), as txtcolr() takes them.  A
 * button keeps the colour for its disabled state in di_h; the screens
 * disable the button of the current choice -- the page, the category, the
 * team -- so that one is drawn pressed and in INK_CHOSEN.  The colours are
 * ALWAYS.TLB's palette (colours.h).  DA_CHOSEN sets the disabled colour.
 */
#define INK(fg, bg)	((bg) << 4 | (fg))
#define INK_BG		0xf0		/* the background half */
#define INK_LABEL	INK(CLR_WHITE, CLR_TEAL)	/* on a button: 209 */
#define INK_CHOSEN	INK(CLR_RED, CLR_TEAL)	/* the choice: 210 */
#define INK_DIMMED	INK(CLR_GREY, CLR_WHITE)	/* disabled: 25 */
#define INK_TEXT	INK(CLR_BLACK, CLR_WHITE)	/* plain text: 16 */
#define INK_HEADING	INK(CLR_BLUE, CLR_WHITE)	/* a heading: 22 */

/*
 * The key codes of DA_KEY and DA_KEY2, as keymatch() reads them; any other
 * code is that character, in either case.
 */
#define DK_NONE		0
#define DK_F(n)		(15 + (n))	/* F1..F10: K_F(n) - K_SPECIAL */
#define DK_ANY		'*'		/* any key */
#define DK_ESC		'#'		/* Esc or ` */
#define DK_RETURN	'@'		/* Return or Enter */

struct dlgitem {
	WORD	(*di_proc)();		/* +0 the item's procedure, one of dlgtype[] */
	WORD	(*di_call)();		/* +4 called when the item's value changes */
	WORD	*di_var;		/* +8 the variable the item shows; a pop-up
					   menu keeps its MENU * here */
	BYTE	*di_text;		/* +12 */
	WORD	di_y;			/* +16 */
	WORD	di_x;			/* +18 */
	WORD	di_cursor;		/* +20 its own mouse pointer (PTR_...),
					   or 0 for PTR_ITEM */
	WORD	di_h;			/* +22 a height; see DA_H's aliases */
	WORD	di_w;			/* +24 a pop-up's selected entry */
	WORD	di_img;			/* +26 */
	BYTE	di_flag;		/* +28 bit 0 or 1 disables the item */
	BYTE	di_29;			/* +29 */
	BYTE	di_30;			/* +30 */
	BYTE	di_color;		/* +31 */
};

#endif
