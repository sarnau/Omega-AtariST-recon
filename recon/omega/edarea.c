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
 * THE KEY CODES.  8, 9, 10, 13 and 19 are ASCII; 257..264 and 266 are the
 * keypad's eight directions and Delete, laid out clockwise from the
 * north-east: 257 page up, 258 right, 259 page down, 260 down, 261 end,
 * 262 left, 263 home (mark 0), 264 up, 266 forward delete.  Return inserts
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

EXTERN VOID EdSaveUndo();		/* 0x918e */
EXTERN WORD dlgproc();			/* 0xc124 */
EXTERN VOID butpanl();			/* 0xe704 */
EXTERN VOID eddelc();			/* 0x1043a */
EXTERN WORD edcol();			/* 0x109f4 */
EXTERN WORD edselon();			/* 0x10a78 */
EXTERN VOID edmove();			/* 0x10c5e */
EXTERN BOOLEAN ednextl();		/* 0x10d1e */
EXTERN BOOLEAN edbol();			/* 0x10daa */
EXTERN VOID edsetmk();			/* 0x10f62 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN WORD edmkpos();			/* 0x1102c */
EXTERN VOID EdDisplay();		/* 0x110d2 */
EXTERN VOID EdScroll();			/* 0x1131a */
EXTERN VOID edtocol();			/* 0x11566 */
EXTERN VOID EdSetPoint();		/* 0x115de */
EXTERN VOID edcursw();			/* 0x11706 */
EXTERN VOID EdShowPnt();		/* 0x11784 */
EXTERN VOID edwrap();			/* 0x11848 */
EXTERN VOID eddelsl();			/* 0x11a7e */
EXTERN WORD edtype();			/* 0x1296e */
EXTERN VOID idle_tick();		/* 0x15dd0 */
EXTERN VOID butclr();			/* 0x1caa2 */
EXTERN WORD buttop();			/* 0x1cab6 */
EXTERN VOID butnext();			/* 0x1d7f2 */
EXTERN LONG timrd();			/* 0x2b094 */
EXTERN BYTE mouclik();			/* 0x2ba7e */
EXTERN VOID unscale();			/* 0x2c002 */
EXTERN VOID beep();			/* 0x2cfac */

EXTERN BYTE edfilt;			/* 0x36be4 */
EXTERN BYTE edcmd;			/* 0x38f8c */
EXTERN BYTE edchg;			/* 0x390ba */

struct dlgitem {
	BYTE	di_0[16];
	WORD	di_y;			/* +16 */
	WORD	di_x;			/* +18 */
	WORD	di_20;
	WORD	di_h;			/* +22 rows * 4 */
	WORD	di_w;			/* +24 */
	WORD	di_26;
	BYTE	di_flag;		/* +28 bit 0 or 1 disables the item */
};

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
	case 5:
		if (item->di_flag & 3)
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
					edcmd = edselon() ? 2 : 4;
					EdSaveUndo();
				}
				if (edselon())
					eddelsl();
				else if (edmkpos(0) < 0) {
					edmove(-1);
					eddelc();
					if (!edfilt) {
						edwrap();
						edchg = -1;
					}
				} else
					beep();
				break;
			case 266:
				if (!edfilt) {
					edcmd = 4;
					EdSaveUndo();
				}
				if (edselon())
					eddelsl();
				else if (edmkpos(1) > 0) {
					eddelc();
					if (!edfilt) {
						edwrap();
						edchg = -1;
					}
				} else
					beep();
				break;
			case 264:
				if (!edfilt) {
					c = edcol();
					edbol();
					edtocol(c);
				}
				break;
			case 260:
				if (!edfilt) {
					c = edcol();
					ednextl();
					edtocol(c);
				}
				break;
			case 258:
				edmove(1);
				break;
			case 262:
				edmove(-1);
				break;
			case 263:
				edmark(0);
				EdShowPnt();
				break;
			case 261:
				edmark(1);
				EdShowPnt();
				break;
			case 257:
				if (!edfilt) {
					c = edcol();
					for (i = 0; i < 12; i++)
						edbol();
					edtocol(c);
				}
				break;
			case 259:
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
					if (!edmkpos(1))
						edmove(-1);
					edsetmk(4);
					edmove(1);
					edcursw((BYTE) -1);
				}
				break;
			default:
				return (0);
			}
		EdShowPnt();
		return ((BYTE) -1);
	case 2:
		if (item->di_flag & 3)
			return (0);
		unscale(item->di_y, item->di_x, y, x, &r, &c);
		return (r >= 0 && r < item->di_h && c >= 0 && c < item->di_w);
	case 3:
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
		edsetmk(4);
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
		if (!edmkpos(4))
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
