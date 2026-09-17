/*
 * TMLIST.C - the scroll bar dialog item procedure, at 0x27e00 (1450 bytes).
 *
 * One function, the item-type procedure that dlgadd() installs for every
 * scroll bar in the dialogs (authscr, terscr, btlscr, setbatl, simset,
 * teamsel, tnkpane, edtloop hold its address).  The item is the dialog's
 * own struct dlgitem -- the layout sldhit.c and slddrag.c call SLIDE:
 * di_var is the value, di_h the trough length, di_w one past the largest
 * value, di_flag & 64 a bar that runs across rather than down.
 *
 *   0   clamp *di_var to 0..di_w
 *   1   paint the two arrows (IMG_LEFT/IMG_RIGHT or IMG_UP/IMG_DOWN), set the
 *       redraw bit, and let sldset() draw the thumb
 *   2   hit test on the bar's strip, arrows included
 *   3   press: an arrow or a trough half goes to sldhit() with step
 *       SL_BACK/SL_FWD or SL_PAGEBACK/SL_PAGEFWD, the thumb to slddrag()
 *       with the grab offset
 *   4,5 nothing
 *   32  set the value; 35 point the item at another value; 36 set the range
 *   everything else goes to dlgproc()
 *
 * The value word is a union: 35 reads the argument as a long, the rest as
 * two words, exactly as dlgproc.c declares it.
 *
 * NAMES.  tmlist is what all eight committed callers call 0x27e00; the
 * binary has no string for it, so it stays, though the function is the
 * scroll bar, not a list.  Every EXTERN is spelled as its defining module
 * or committed callers spell it.
 *
 * FLAGS: c068 -s -j -c -Z; c168 base plus -N -6 -J; as68 -j -k -q -r -m -x
 * (-g inert).  -j: the default is reached by jmp; -Z: the chain opens with
 * cmp #0; -c: the byte local at -9; -N: the (BYTE)-1 arm of the ?: is
 * widened; -6: di_h folds into the add; -J: *di_var and di_w compare
 * against memory; as68 -x keeps the break before the default word-sized.
 */
#include "portab.h"

/*
 * sldhit() and slddrag() return a BYTE, but the calls here were compiled
 * against WORD declarations; SLDHIT_WORD and SLDDRAG_WORD keep sldhit.h and
 * slddrag.h from declaring them BYTE.
 */
#define SLDHIT_WORD
EXTERN WORD sldhit();			/* 0x277fc */
#define SLDDRAG_WORD
EXTERN WORD slddrag();			/* 0x27aa8 */

#include "coords.h"
#include "dialog.h"
#include "dlgproc.h"
#include "scalrel.h"
#include "slddrag.h"
#include "slddraw.h"
#include "sldhit.h"
#include "sldpos.h"
#include "sldset.h"
#include "slider.h"
#include "tdraw.h"
#include "tile.h"
#include "tmlist.h"
#include "unscale.h"

WORD tmlist(item, action, v)
struct dlgitem *item;
WORD action;
union {
	struct { WORD y, x; } w;
	LONG l;
} v;
{
	WORD	r;
	WORD	c;
	WORD	pos;
	WORD	end;
	BYTE	across;

	across = (item->di_flag & DF_ALT) ? (BYTE) -1 : 0;
	switch (action) {
	case DM_INIT:
		if (*item->di_var < 0)
			*item->di_var = 0;
		else if (*item->di_var >= item->di_w)
			*item->di_var = item->di_w;
		break;
	case DM_DRAW:
		item->di_flag |= DF_DRAWN;
		if (across) {
			Tdraw(item->di_y, item->di_x - 6, TG_ALWAYS, IMG_LEFT);
			Tdraw(item->di_y, item->di_x + item->di_h + 2,
			    TG_ALWAYS, IMG_RIGHT);
		} else {
			Tdraw(item->di_y - 5, item->di_x, TG_ALWAYS, IMG_UP);
			Tdraw(item->di_y + item->di_h + 6, item->di_x,
			    TG_ALWAYS, IMG_DOWN);
		}
		sldset(item, -1);
		break;
	case DM_HIT:
		unscale(item->di_y, item->di_x, v.w.y, v.w.x, &r, &c);
		if (across)
			return (r >= 0 && r < 4 && c >= -6 && c < item->di_h + 10);
		else
			return (r >= -6 && r < item->di_h + 10 && c >= 2 && c < 6);
	case DM_PRESS:
		unscale(item->di_y, item->di_x, v.w.y, v.w.x, &r, &c);
		if (across) {
			if (c < 0)
				return ((BYTE) sldhit(item, item->di_y,
				    item->di_x - 6, IMG_LEFT, SL_BACK));
			else if (c > item->di_h + 4)
				return ((BYTE) sldhit(item, item->di_y,
				    item->di_x + item->di_h + 2,
				    IMG_RIGHT, SL_FWD));
			else {
				pos = sldpos(item, *item->di_var);
				scalrel(0, pos, 0, HALVES(4), &r, &end);
				v.w.y = v.w.x;
				r = item->di_x;
			}
		} else {
			if (r < 0)
				return ((BYTE) sldhit(item, item->di_y - 5,
				    item->di_x, IMG_UP, SL_BACK));
			else if (r > item->di_h + 4)
				return ((BYTE) sldhit(item, item->di_y + item->di_h + 6,
				    item->di_x, IMG_DOWN, SL_FWD));
			else {
				pos = sldpos(item, *item->di_var);
				scalrel(pos, 0, HALVES(4), 0, &end, &c);
				r = item->di_y;
			}
		}
		if (v.w.y < pos)
			return ((BYTE) sldhit(item, r, pos, SL_NOTILE,
			    SL_PAGEBACK));
		else if (v.w.y >= end)
			return ((BYTE) sldhit(item, end, r + item->di_h + 4,
			    SL_NOTILE, SL_PAGEFWD));
		return ((BYTE) slddrag(item, pos - v.w.y));
	case DM_RUN:
	case DM_KEY:
		break;
	case DA_VALUE:
		r = *item->di_var;
		if (v.w.y != r) {
			*item->di_var = v.w.y;
			sldset(item, r);
		}
		break;
	case DA_VAR:
		r = *item->di_var;
		item->di_var = v.l;
		if (r != *item->di_var)
			sldset(item, r);
		break;
	case DA_W:
		if (v.w.y < 0)
			v.w.y = 0;
		if (item->di_w != v.w.y) {
			r = sldpos(item, *item->di_var);
			item->di_w = v.w.y;
			if (*item->di_var >= v.w.y)
				*item->di_var = v.w.y - 1;
			slddraw(item, r, sldpos(item, *item->di_var));
		}
		break;
	default:
		return (dlgproc(item, action, v.w.y, v.w.x));
	}
	return (0);
}
