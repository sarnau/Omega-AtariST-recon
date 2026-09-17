/*
 * EDAREA.C - the edit area's dialog item procedure, at 0x11ad2..0x12080
 * (1454 bytes), and 58 bytes of .data at 0x32472 -- the key switch's search
 * table -- between the "No window in ..." pool at 0x32414 and the "%s" at
 * 0x324ac that 0x12238 pushes.
 *
 *   0x11ad2  edarea   1432  the edit area: hit test, key, click-and-drag
 *   0x1206a  edaidle    22  a dlgrun idle procedure: redraw the edit area
 *
 * EDAREA is the item procedure every text field in the program hands its
 * messages to: logdlg.c's logedit (0x12d0e) and fsdisk.c's fsedit (0x14c82)
 * both call it, and logdraw (0x13136) installs it directly as item 4's
 * procedure.  It answers three messages and passes everything else to the
 * base item procedure at 0xc124:
 *
 *   2  hit test.  unscale() turns the mouse point into the item's own
 *      quarter-cell coordinates and the answer is whether it lands inside
 *      di_h by di_w.  A disabled item (di_flag & 3) is never hit.
 *   3  click.  Set the point where the mouse went down, anchor mark 4, then
 *      spin reading the mouse: every time the cell under it changes the
 *      selection is dragged to it, and a row outside 0..13 scrolls the
 *      window one line.  In the program editor (edfilt == 0) a click also
 *      abandons a half-built syntax word -- butclr(), butnext(), butpanl().
 *   5  key.  A printable character goes to edtype(); everything else is the
 *      switch below.
 *
 * THE KEY SWITCH has fourteen cases and is too sparse for a jump table, so
 * c068 emits Origin's searched form: fourteen case values, then fourteen
 * word offsets from _edarea, then the default's, and the library helper at
 * 0x30a52 binary-searches the first half and adds the matching offset to a0.
 * All three sites of that shape in OMEGA.PRG (0x74fe, 0xbb1c, 0x11dc2) are
 * identical; this is the new c068 -B.
 *
 * THE KEY CODES.  8, 9, 10, 13 and 19 are ASCII; the rest are keyget.h's
 * keypad directions and Delete: K_KP9 page up, K_RIGHT, K_KP3 page down,
 * K_DOWN, K_KP1 end, K_LEFT, K_KP7 home (mark 0), K_UP, and K_DELETE a
 * forward delete.  Return inserts
 * a newline and then a tab, which is the program editor's auto-indent, and
 * only when edfilt is 0 -- a filtered field (the ID disk's name and
 * password, "Save As:") takes neither.  19 toggles the selection anchor.
 * Page up and down move twelve lines; the drag scroll uses 14, the window's
 * row count.
 *
 * NAMES.  edarea is committed fsdisk.c's and logdlg.c's.  EdSetPoint
 * (0x115de) is the binary's own -- it pushes "No window in EdSetPoint"
 * (0x32442) at 0x115ec.  EdDisplay, EdScroll and EdShowPnt likewise;
 * eddelc, edcol, edmove, ednextl, edbol, edsetmk, edmark, edmkpos, edcursw,
 * eddelsl, edtype, EdSaveUndo, edcmd, edchg, edfilt, idle_tick, butclr,
 * buttop, butnext, timrd, mouclik, unscale and beep are committed.
 * COINED HERE: edaidle (0x1206a), edtocol (0x11566, the inverse of edcol --
 * walk the point forward to a display column, tabs to 4), edselon (0x10a78,
 * `edwin && edwin->ew_sel'), edwrap (0x11848, the paragraph re-wrap
 * edbswap.c's comment already points at), butpanl (0xe704, the syntax
 * button panel's layout and redraw), dlgproc (0xc124, the base dialog item
 * procedure the twelve item procedures fall back on), `switch' for the
 * library helper at 0x30a52, and struct dlgitem with di_y/di_x/di_h/di_w
 * and di_flag.
 *
 * BYTE-IDENTICAL: 1454 bytes of text, 0 masked and 0 strong mismatches, and
 * 58 bytes of data identical to the image.  Each function alone, and the
 * module, matches exactly once in the text.
 *
 * FLAGS: c068 -s -j -c -B; c168 the region's base plus -Q -W -J; as68
 * -j -k -q -r -m -g -D -x; optimize -r -x -a.  Every one of -j -c -B -Q -W
 * -J -D -x is load-bearing: dropping any one of them breaks the build.
 */
#include "portab.h"

/*
 * edtype() returns a BYTE, but the calls here were compiled against
 * a WORD declaration; EDTYPE_WORD keeps edcursor.h from declaring it BYTE.
 */
#define EDTYPE_WORD
EXTERN WORD edtype();			/* 0x1296e */

#include "butinit.h"
#include "butnext.h"
#include "butpanl.h"
#include "buttop.h"
#include "commons.h"
#include "dialog.h"
#include "dlgproc.h"
#include "dlgtone.h"
#include "dupmode.h"
#include "edarea.h"
#include "edcmds.h"
#include "edcursor.h"
#include "eddisp.h"
#include "edinsdel.h"
#include "editor.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "keyget.h"
#include "mouclik.h"
#include "sndidle.h"
#include "timrd.h"
#include "unscale.h"

/* message 5 delivers the key in y; 2 and 3 deliver the mouse in (y, x) */
WORD edarea(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	LONG	t;
	WORD	r;
	WORD	c;
	WORD	pr;
	WORD	pc;
	WORD	i;
	BYTE	down;

	switch (action) {
	case DM_KEY:
		if (item->di_flag & (DF_DISABLED | DF_HIDDEN))
			return (0);
		if (y >= ' ' && y <= '~')
			return ((BYTE) edtype(y));
		else
			switch (y) {
			case '\n':
			case '\r':
				return (edfilt == 0 && edtype('\n') && edtype('\t'));
			case '\t':
				return ((BYTE) edtype('\t'));
			case '\b':
				if (!edfilt) {
					edcmd = edselon() ? EC_CUT : EC_TYPING;
					EdSaveUndo();
				}
				if (edselon())
					eddelsl();
				else if (edmkpos(MK_START) < 0) {
					edmove(-1);
					eddelc();
					if (!edfilt) {
						edwrap();
						edchg = -1;
					}
				} else
					beep();
				break;
			case K_DELETE:
				if (!edfilt) {
					edcmd = EC_TYPING;
					EdSaveUndo();
				}
				if (edselon())
					eddelsl();
				else if (edmkpos(MK_END) > 0) {
					eddelc();
					if (!edfilt) {
						edwrap();
						edchg = -1;
					}
				} else
					beep();
				break;
			case K_UP:
				if (!edfilt) {
					c = edcol();
					edbol();
					edtocol(c);
				}
				break;
			case K_DOWN:
				if (!edfilt) {
					c = edcol();
					ednextl();
					edtocol(c);
				}
				break;
			case K_RIGHT:
				edmove(1);
				break;
			case K_LEFT:
				edmove(-1);
				break;
			case K_KP7:
				edmark(MK_START);
				EdShowPnt();
				break;
			case K_KP1:
				edmark(MK_END);
				EdShowPnt();
				break;
			case K_KP9:
				if (!edfilt) {
					c = edcol();
					for (i = 0; i < 12; i++)
						edbol();
					edtocol(c);
				}
				break;
			case K_KP3:
				if (!edfilt) {
					c = edcol();
					for (i = 0; i < 12; i++)
						ednextl();
					edtocol(c);
				}
				break;
			case 19:
				if (edselon())
					edcursw(0);
				else {
					if (!edmkpos(MK_END))
						edmove(-1);
					edsetmk(MK_ANCHOR);
					edmove(1);
					edcursw((BYTE) -1);
				}
				break;
			default:
				return (0);
			}
		EdShowPnt();
		return ((BYTE) -1);
	case DM_HIT:
		if (item->di_flag & (DF_DISABLED | DF_HIDDEN))
			return (0);
		unscale(item->di_y, item->di_x, y, x, &r, &c);
		return (r >= 0 && r < item->di_h && c >= 0 && c < item->di_w);
	case DM_PRESS:
		unscale(item->di_y, item->di_x, y, x, &pr, &pc);
		if (!edfilt && !buttop()) {
			butclr();
			butnext((BYTE) -1);
			butpanl((BYTE) -1);
		}
		pr >>= 2;
		pc >>= 2;
		edcursw(0);
		EdSetPoint(pr, pc);
		edsetmk(MK_ANCHOR);
		edcursw((BYTE) -1);
		EdDisplay(0);
		do {
			down = mouclik(&r, &c);
			unscale(item->di_y, item->di_x, r, c, &r, &c);
			r >>= 2;
			c >>= 2;
			if (r != pr || c != pc || r < 0 || r >= 14) {
				EdSetPoint(r, c);
				if (!edfilt && (r < 0 || r >= 14)) {
					t = timrd();
					EdScroll(r < 0 ? -1 : 1, 0);
					while (t > timrd())
						idle_tick();
				}
				EdDisplay(0);
				pr = r;
				pc = c;
			}
		} while (!down);
		if (!edmkpos(MK_ANCHOR))
			edcursw(0);
		return ((BYTE) -1);
	default:
		return (dlgproc(item, action, y, x));
	}
}

WORD edaidle()
{
	EdDisplay(0);
	return (-1);
}
