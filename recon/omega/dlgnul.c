/*
 * DLGNUL.C - the menu bar's dialog item procedure, at 0x22860..0x2293a.
 *
 * One link a6 frame, 218 bytes, no tail gap, between committed mnuqry.c
 * (0x227ae) and mnusel.c (0x2293a).
 *
 * NAME.  dlgnul is what fourteen committed screens call the procedure they
 * register (authscr, terscr, runsim, btlscr, dsgscr, chasscr, dupscr,
 * srchdlg, edtloop twice, posset, mainscr, simset, teamsel); mnubtrk.c and
 * mnubkey.c already describe this body.  Kept.
 *
 * It is the item that stands for the menu bar in every screen's dialog:
 *   2  hit test -- the point, unscaled against 8000,8000, is on the bar if
 *      its row is above 4, or 5 when a menu asked for the lowered bar
 *      (bit 4 of mnuflag, which mnuadd propagates);
 *   3  press -- run the bar tracker, keep the packed selection in mnupend
 *      and answer whether anything was chosen;
 *   5  key -- the same through the bar-wide key matcher;
 * and every other message goes to the generic dlgproc.
 *
 * The default is reached with an absolute jmp (c068 -j), and `mnupend =
 * ...; return (mnupend > 0);' tests the global in place after the store.
 *
 * BYTE-IDENTICAL: 218 bytes, 0 masked and 0 strong mismatches.  No .data:
 * the four zero bytes after mnuqry's literal are setidle.c's idlefn.  The
 * masked skeleton occurs once in the text.
 *
 * FLAGS: the menu group's c168 baseline, nothing added; c068 -s -j; as68
 * -j -k -q -r -m -g -x (the jmp's label is not shortened across).
 */
#include "portab.h"

typedef struct {
	BYTE	cnt;			/* menus on the bar */
	BYTE	flag;			/* 0x10: the bar is five units high */
} MNUSTAT;
EXTERN MNUSTAT mnustat;		/* 0x36f44 -- mnunew.c */

EXTERN WORD dlgproc();			/* 0xc124 */
EXTERN WORD mnubkey();			/* 0x223c0 */
EXTERN WORD mnubtrk();			/* 0x22418 */
EXTERN VOID unscale();			/* 0x2c002 */

EXTERN WORD mnupend;			/* 0x36fa6 -- (menu << 8) + item */

WORD dlgnul(item, msg, y, x)
BYTE *item;
WORD msg;
WORD y;
WORD x;
{
	WORD	py;
	WORD	px;

	switch (msg) {
	case 2:
		unscale(8000, 8000, y, x, &py, &px);
		return (py < ((mnustat.flag & 16) ? 5 : 4));
	case 3:
		mnupend = mnubtrk(y, x);
		return (mnupend > 0);
	case 5:
		mnupend = mnubkey(y);
		return (mnupend > 0);
	default:
		return (dlgproc(item, msg, y, x));
	}
}
