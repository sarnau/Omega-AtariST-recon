/*
 * TBLIT.C - the clipped tile blitter, at 0x1727c..0x1764e.  DEAD CODE.
 *
 * One link a6 frame, 978 bytes.
 *
 * NOTHING CALLS IT -- no absolute reference, no pc-relative jsr, jmp, bsr,
 * bra, lea or pea landing on it, and the word 0x727c in no offset table.
 * And it could not do anything if something did: the three blitters it
 * draws through, blthit, bltcopy and bltmask, are empty link/unlk/rts stubs
 * in committed gfxasm.s.  Tdraw draws through its own renderers instead.
 * This is an earlier blitter the shipped game left behind, together with
 * tfill.c, its equally unreferenced neighbour.
 *
 * Tblit(y, x, group, tile, mode) clips a tile to the window: it trims whole
 * rows top and bottom, skips whole units at each side and builds a partial
 * bit mask for each edge from lftmask and rgtmask, then draws plane by
 * plane between mouhide and moudraw -- copy, mask, or hit-test, as mode
 * says.  A type with bit 0x80 is a one-plane tile.
 *
 * NAMES.  Tblit is COINED on the library's T prefix, lftmask 0x32b0a and
 * rgtmask 0x32b2a from their contents.  Tlocate, TILEHDR and pixfrac are
 * the committed files'.
 *
 * BYTE-IDENTICAL: 978 bytes, 0 masked and 0 strong mismatches.  The masked
 * skeleton occurs once in the text.
 *
 * FLAGS: the base plus -Y -X -K -1 -U -@bopnr -@eqopcr -@adrnr and the new
 * -@idxcall, with c068 -c.
 * NEW FLAG -@idxcall: a subscript containing a call is not folded into
 * 0(a0,d0.w); the original adds the address up.  Forced onto every
 * committed module: 0 objects change.
 * Two further changes came with it: a T_LONG row for ctbop06ah under
 * -@adrnr, and a correction to the unconditional shift-by-call fix --
 * ctshf05c now takes any left operand but only when the result lands in
 * d0, with ctshf05r above d0.  Without it `(cliplft - x) >> pixshft()' was
 * still miscompiled here.  Every committed module, the corpus and
 * COMMAND.PRG rebuild identically.
 */
#include "portab.h"

typedef struct {
	WORD th_rows;
	WORD th_y;
	WORD th_x;
	BYTE th_width;
	BYTE th_type;
} TILEHDR;

EXTERN BYTE *Tlocate();			/* 0x15e76 */
EXTERN WORD pixfrac();			/* 0x17242 */
EXTERN BYTE scrback();			/* 0x29f0c */
EXTERN WORD pixshft();			/* 0x2a054 */
EXTERN WORD numplan();			/* 0x2a060 */
EXTERN VOID setplan();			/* 0x2a08a */
EXTERN VOID drwmove();			/* 0x2a0e6 */
EXTERN BYTE blthit();			/* 0x2a892 */
EXTERN VOID bltcopy();			/* 0x2a89a */
EXTERN VOID bltmask();			/* 0x2a8a2 */
EXTERN VOID mouhide();			/* 0x2b7e4 */
EXTERN VOID moudraw();			/* 0x2b886 */
EXTERN VOID scalexy();			/* 0x2be24 */

EXTERN WORD lftmask[];			/* 0x32b0a */
EXTERN WORD rgtmask[];			/* 0x32b2a */
EXTERN WORD clipbot;			/* 0x38f1e */
EXTERN WORD cliplft;			/* 0x38f86 */
EXTERN WORD cliptop;			/* 0x39144 */
EXTERN WORD cliprgt;			/* 0x392a8 */

BYTE Tblit(y, x, group, tile, mode)
WORD y, x, group, tile;
BYTE mode;
{
	TILEHDR hdr;
	BYTE *data;
	BYTE *mask;
	WORD w;
	WORD rowsz;
	WORD top;
	WORD lskip;
	WORD rskip;
	WORD over;
	WORD plane;
	WORD nplanes;
	WORD bitoff;
	WORD lmask;
	WORD rmask;
	BYTE hit;

	if ((data = Tlocate(group, tile, &hdr)) == 0)
		return 0;
	scalexy(y, x, &y, &x);
	x -= hdr.th_x;
	y -= hdr.th_y;
	w = hdr.th_width & 0xff;
	if (y >= clipbot || y + hdr.th_rows <= cliptop || x >= cliprgt ||
	    x + (w << pixshft()) <= cliplft)
		return 0;
	nplanes = ((hdr.th_type & 0xff) & 0x80) ? 1 : numplan();
	if (((hdr.th_type & 0xff) & 15) > 3)
		return 0;
	rowsz = hdr.th_rows * w;
	if (y < cliptop)
		top = cliptop - y;
	else
		top = 0;
	if (y + hdr.th_rows > clipbot)
		hdr.th_rows = clipbot - y;
	if (x < cliplft) {
		lskip = ((cliplft - x) >> pixshft()) & ~1;
		lmask = lftmask[pixfrac(cliplft - x)];
		x += lskip << pixshft();
	} else {
		lskip = 0;
		lmask = -1;
	}
	if (x + (w << pixshft()) > cliprgt) {
		over = x + (w << pixshft()) - cliprgt;
		rskip = (over >> pixshft()) & ~1;
		rmask = rgtmask[pixfrac(over)];
	} else {
		rskip = 0;
		rmask = -1;
	}
	y += top;
	data += top * w + lskip;
	rskip += lskip;
	w -= rskip;
	hdr.th_rows -= top;
	if (hdr.th_rows > 0 && w > 0) {
		if (scrback())
			mouhide(y, x, y + hdr.th_rows, x + (w << pixshft()));
		bitoff = pixfrac(x);
		hit = 0;
		if (mode && mode != 2) {
			drwmove(y, x);
			for (plane = 0; plane < numplan(); plane++) {
				setplan(plane);
				hit |= blthit(data, hdr.th_rows, w, rskip, lmask, rmask, bitoff);
			}
		} else {
			drwmove(y, x);
			mask = data;
			if ((hdr.th_type & 0xff) & 2)
				data += rowsz;
			for (plane = 0; plane < nplanes; plane++) {
				setplan(plane);
				if (mode)
					bltmask(data, mask, hdr.th_rows, w, rskip, lmask, rmask, bitoff);
				else
					bltcopy(data, hdr.th_rows, w, rskip, lmask, rmask, bitoff);
				data += rowsz;
			}
		}
		if (scrback())
			moudraw();
	}
	return hit;
}
