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

EXTERN VOID DLItem();			/* 0xd890 */
EXTERN WORD align4();			/* 0xe55e */
EXTERN VOID ttldraw();			/* 0xe570 */
EXTERN WORD ttlhit();			/* 0xe5cc */
EXTERN VOID ttlmark();			/* 0xe660 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID butback();			/* 0x1cd48 */
EXTERN VOID butadd();			/* 0x1ce1a */
EXTERN BYTE *ButGetWd();		/* 0x1d1c0 */
EXTERN WORD butskip();			/* 0x1d394 */
EXTERN WORD synkind();			/* 0x1d6e4 */
EXTERN BOOLEAN butsub();		/* 0x1d738 */
EXTERN VOID butnext();			/* 0x1d7f2 */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID scrcopy();			/* 0x29e16 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN WORD scrhigh();			/* 0x2a01c */
EXTERN VOID scalexy();			/* 0x2be24 */
EXTERN VOID unscale();			/* 0x2c002 */

EXTERN BYTE edspcl;			/* 0x36aec */
EXTERN WORD pnlncol;			/* 0x36b00 */
EXTERN WORD butrows;			/* 0x36b02 */
EXTERN WORD pnldx;			/* 0x36b04 */
EXTERN WORD pnlx;			/* 0x36b06 */
EXTERN WORD pnldy;			/* 0x36b18 */
EXTERN WORD pnlbw;			/* 0x36b1a */
EXTERN WORD pnly;			/* 0x36b1c */
EXTERN WORD pnlnrow;			/* 0x36b20 */
EXTERN WORD butwid;			/* 0x3927c */
EXTERN WORD syntype;			/* 0x3927e */
EXTERN WORD synarg;			/* 0x39280 */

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
	Tdraw(8000, 8000, 1, 4);
	butrows = butsub() ? 6 : 0;
	if (syntype == 0 || synarg == 0 || syntype == 70 || syntype == 60)
		pnlnrow = pnlncol = 0;
	else {
		pnlnrow = syntype;
		pnlncol = synarg;
		pnlbw = butwid * 4 + 8;
		vgap = (22 - butrows - pnlnrow * 4) / (pnlnrow + (pnlnrow > 2 ? -1 : 1));
		hgap = (136 - pnlncol * pnlbw) / (pnlncol +
			(pnlbw * pnlncol > 120 || pnlncol == 3 && pnlnrow == 4 ? -1 : 0));
		pnly = 9973 + butrows + (pnlnrow <= 2 ? vgap : 0);
		pnlx = 8012 + (pnlncol == 3 && pnlnrow == 4 || pnlbw * pnlncol > 120 ?
			0 : hgap / 2);
		if (hgap <= 4 && pnlncol == 2)
			hgap = hgap * pnlncol / (pnlncol - 1);
		pnldy = 4 + vgap;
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

	if (action == -2) {
		if (butsub() && ttlhit(y, x))
			return (100);
		unscale(pnly, align4(pnlx), y, x, &y, &x);
		for (r = ry = 0; r < pnlnrow; r++, ry += pnldy)
			for (c = cx = 0; c < pnlncol; c++, cx += pnldx)
				if (y >= ry && y < ry + 5 && x >= align4(cx)
				    && x < align4(cx + pnlbw))
					return (r * pnlncol + c + 1);
	} else if (action == -3) {
		if (y == 100)
			ttlmark();
		else {
			ry = pnly + (y - 1) / pnlncol * pnldy;
			cx = align4(pnlx + (y - 1) % pnlncol * pnldx);
			scalexy(ry, cx, &px, &py);
			px++;
			if (scrhigh() >= 300)
				px++;
			fillrec(px, py, ry + 5, cx + pnlbw, 129);
		}
	} else if (action == -4) {
		if (y == 100)
			butback();
		else
			butadd(y);
		if (y == 12)
			edspcl = (BYTE) -1;
		butnext((BYTE) -1);
		if (synkind() || y == 12)
			DLItem(4, 20);
		butpanl((BYTE) -1);
	}
	return (0);
}
