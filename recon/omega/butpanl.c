/*
 * BUTPANL.C - the program editor's syntax button panel, at 0x0e704..0x0ec30
 * (1324 bytes).  Two link a6 frames, no tail gap, no literals.
 *
 *   0x0e704  butpanl  726  lay out and draw the button grid
 *   0x0e9da  butproc  598  the panel's item procedure: hit test (-2),
 *                          highlight (-3), press (-4)
 *
 * The grid is syntype rows by synarg columns of butwid-character buttons.
 * butpanl computes the button width, the gaps, the origin and the pitch --
 * a panel too wide for 120 units or a 3-by-4 grid loses its outer gaps --
 * and draws every button with pnltitl(ButGetWd()).  butproc answers 100 for
 * the title line and button index + 1 otherwise; pressing the title backs
 * out of the partial command, pressing button 12 starts a special command.
 *
 * NAMES.  butpanl is committed edarea.c's and editscr.c's.  COINED: butproc
 * 0xe9da and the layout globals pnlncol 0x36b00, pnldx 0x36b04, pnlx
 * 0x36b06, pnldy 0x36b18, pnlbw 0x36b1a, pnly 0x36b1c, pnlnrow 0x36b20.
 * butrows 0x36b02 is dupscr.c's name, but it holds the title band's height
 * (6 or 0), not a count of rows.  align4, ttldraw, ttlhit and ttlmark are
 * dupscr.c's -- and every call to them is from here or above, so they very
 * likely belong to this file rather than to the Duplicator: dupscr.c and
 * this file concatenate byte-identically under the union of their flags.
 *
 * FLAGS: the base WITHOUT -q (with it, `136 - ...' and `8012 + ...' load the
 * constant too late), plus -K -W -X and the new -@divexl.  A word divide by
 * a computed operand widens its left operand AFTER evaluating the right one:
 * the only three `divs Dn,Dm' with n != m in the image, 0xe7dc, 0xe82e and
 * 0xe8c2, are all here and all widen late, and the early shape occurs
 * nowhere.  Forced on for every committed module, the flag changes none.
 */
#include "portab.h"
#include "butadd.h"
#include "butback.h"
#include "butgetwd.h"
#include "butnext.h"
#include "butpanl.h"
#include "butskip.h"
#include "butsub.h"
#include "buttons.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "dupmode.h"
#include "dupscr.h"
#include "editscr.h"
#include "edtloop.h"
#include "fillrec.h"
#include "keyget.h"
#include "pnltitl.h"
#include "scrcopy.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "scrsize.h"
#include "synkind.h"
#include "tdraw.h"
#include "unscale.h"

/*
 * The panel's layout, in half cells: the area the grid shares out, one
 * button's height, the title band over a partial command, and the width
 * past which a grid loses its outer gaps.
 */
#define PN_AREAH	22
#define PN_AREAW	136
#define PN_BTNH		4
#define PN_TITLEH	6
#define PN_WIDE		120

VOID butpanl(flip)
BYTE flip;
{
	WORD	vgap;
	WORD	hgap;
	WORD	i;
	WORD	j;
	WORD	k;

	if (flip) {
		setshow(0);
		scrcopy();
	}
	Tdraw(AT(0), AT(0), TG_SCREEN, EDT_PANEL);
	butrows = butsub() ? PN_TITLEH : 0;
	if (syntype == 0 || synarg == 0 || syntype == BT_TEMPLATE || syntype == BT_VARLIST)
		pnlnrow = pnlncol = 0;
	else {
		pnlnrow = syntype;
		pnlncol = synarg;
		pnlbw = TITLEW(butwid);
		vgap = (PN_AREAH - butrows - pnlnrow * PN_BTNH)
		    / (pnlnrow + (pnlnrow > 2 ? -1 : 1));
		hgap = (PN_AREAW - pnlncol * pnlbw) / (pnlncol
		    + (pnlbw * pnlncol > PN_WIDE
		    || pnlncol == 3 && pnlnrow == 4 ? -1 : 0));
		pnly = AT_FAR(-27) + butrows + (pnlnrow <= 2 ? vgap : 0);
		pnlx = AT(12) + (pnlncol == 3 && pnlnrow == 4
		    || pnlbw * pnlncol > PN_WIDE ? 0 : hgap / 2);
		if (hgap <= 4 && pnlncol == 2)
			hgap = hgap * pnlncol / (pnlncol - 1);
		pnldy = PN_BTNH + vgap;
		pnldx = pnlbw + hgap;
	}
	if (butsub())
		ttldraw();
	for (k = i = 0; i < pnlnrow; i++)
		for (j = 0; j < pnlncol; j++) {
			pnltitl(pnly + i * pnldy, align4(pnlx + j * pnldx), pnlbw,
				ButGetWd(i * pnlncol + j + k));
			k += butskip(ButGetWd(i * pnlncol + j + k));
		}
	if (flip) {
		scrflip();
		setshow((BYTE) -1);
	}
}

WORD butproc(action, y, x)
WORD action;
WORD y;
WORD x;
{
	WORD	r;
	WORD	c;
	WORD	ry;
	WORD	cx;
	WORD	px;
	WORD	py;

	if (action == AM_HIT) {
		if (butsub() && ttlhit(y, x))
			return (BN_TITLE);
		unscale(pnly, align4(pnlx), y, x, &y, &x);
		for (r = ry = 0; r < pnlnrow; r++, ry += pnldy)
			for (c = cx = 0; c < pnlncol; c++, cx += pnldx)
				if (y >= ry && y < ry + 5 && x >= align4(cx)
				    && x < align4(cx + pnlbw))
					return (r * pnlncol + c + 1);
	} else if (action == AM_MARK) {
		if (y == BN_TITLE)
			ttlmark();
		else {
			ry = pnly + (y - 1) / pnlncol * pnldy;
			cx = align4(pnlx + (y - 1) % pnlncol * pnldx);
			scalexy(ry, cx, &px, &py);
			px++;
			if (scrhigh() >= 300)
				px++;
			fillrec(px, py, ry + 5, cx + pnlbw, CLR_INVERT);
		}
	} else if (action == AM_RUN) {
		if (y == BN_TITLE)
			butback();
		else
			butadd(y);
		if (y == BN_SEARCH)
			edspcl = (BYTE) -1;
		butnext((BYTE) -1);
		if (synkind() || y == BN_SEARCH)
			DLItem(ED_PANEL, DS_EXIT);
		butpanl((BYTE) -1);
	}
	return (0);
}
