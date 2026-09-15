/*
 * TPLANE.C - the two tile plotters below the dispatcher, at 0x1683a..0x16b72.
 *
 * Two link a6 frames and no tail gap, 824 bytes: Tplane 0x1683a (512) and
 * Trle 0x16a3a (312).  Each has exactly one caller, inside the large tile
 * renderer at 0x16b72, which clips a tile and then dispatches on its type:
 * type 5 goes to Trle, the plain types to Tplane with the type byte as the
 * blit mode.  They are that renderer's private helpers.
 *
 * Tplane draws an uncompressed tile a bitplane at a time, the mouse hidden
 * while it draws.  Mode 0 copies and mode 2 masks, taking the first plane
 * as the mask -- but only through the word-at-a-time blitters when the
 * width is even.  An odd width falls through, by a missing break, to the
 * byte blitters bltbcpy and bltbmsk, which modes 1 and 3 use outright.
 * Committed bltbcpy.c had already named "the sprite plotter at 0x1683a"
 * as its only caller.
 *
 * Trle draws a run-length-compressed tile, clipped: it decodes and throws
 * away the rows above the window, then for each visible row unpacks it
 * with unrle into 160 bytes, splits that into four 40-byte planes with
 * toplane, and copies each plane's visible part.
 *
 * NAMES.  Tplane and Trle are COINED on the library's T prefix; no string
 * attests either.
 *
 * BYTE-IDENTICAL: 824 bytes, 0 masked and 0 strong mismatches.  Each
 * function's masked skeleton, and the module's, occurs once in the text.
 * No .data, so no layout evidence.
 *
 * FLAGS: the base plus -Y, -@bopnr (the operand order of x + (w << pixshft())),
 * -M (the load and tst after --top and --rows) and -P, with c068 -Z -- this
 * switch opens with cmp #0 rather than tst, the first switch below 0x2f3e0
 * to confirm what icode.c's note on -Z could only assume.
 */
#include "portab.h"

EXTERN BYTE scrback();			/* 0x29f0c */
EXTERN WORD pixshft();			/* 0x2a054 */
EXTERN VOID setplan();			/* 0x2a08a */
EXTERN VOID drwmove();			/* 0x2a0e6 */
EXTERN VOID bltbcpy();			/* 0x2a39e */
EXTERN VOID bltbmsk();			/* 0x2a424 */
EXTERN VOID blt_mask();			/* 0x2aa34 */
EXTERN VOID blt_copy();			/* 0x2aa9e */
EXTERN BYTE *unrle();			/* 0x2ac86 */
EXTERN VOID toplane();			/* 0x2acca */
EXTERN VOID mouhide();			/* 0x2b7e4 */
EXTERN VOID moudraw();			/* 0x2b886 */

VOID Tplane(data, y, x, rowsz, rows, w, nplane, skip, mode)
BYTE	*data;
WORD	y;
WORD	x;
WORD	rowsz;
WORD	rows;
WORD	w;
WORD	nplane;
WORD	skip;
BYTE	mode;
{
	BYTE	*mask;
	WORD	plane;

	if (scrback())
		mouhide(y, x, y + rows, x + (w << pixshft()));
	switch (mode & 0xff) {
	case 0:
		if (!(w & 1)) {
			for (plane = 0; plane < nplane; plane++) {
				setplan(plane);
				drwmove(y, x);
				blt_copy(data, rows, w, skip);
				data += rowsz;
			}
			break;
		}
	case 1:
		for (plane = 0; plane < nplane; plane++) {
			setplan(plane);
			drwmove(y, x);
			bltbcpy(data, rows, w, skip);
			data += rowsz;
		}
		break;
	case 2:
		if (!(w & 1)) {
			mask = data;
			for (plane = 0; plane < nplane; plane++) {
				data += rowsz;
				setplan(plane);
				drwmove(y, x);
				blt_mask(data, mask, rows, w, skip);
			}
			break;
		}
	case 3:
		mask = data;
		for (plane = 0; plane < nplane; plane++) {
			data += rowsz;
			setplan(plane);
			drwmove(y, x);
			bltbmsk(data, mask, rows, w, skip);
		}
		break;
	}
	if (scrback())
		moudraw();
}

VOID Trle(y, x, rows, w, nplane, top, lskip, rskip, data)
WORD	y;
WORD	x;
WORD	rows;
WORD	w;
WORD	nplane;
WORD	top;
WORD	lskip;
WORD	rskip;
BYTE	*data;
{
	WORD	plane;
	WORD	n;
	WORD	wide;
	BYTE	row[160];
	BYTE	planes[160];

	n = w * nplane;
	wide = w - lskip - rskip;
	while (--top >= 0)
		data = unrle(data, row, n);
	if (scrback())
		mouhide(y, x, y + rows, x + (wide << pixshft()));
	while (--rows >= 0) {
		data = unrle(data, row, n);
		drwmove(y, x);
		toplane(row, planes, 40, n);
		for (plane = 0; plane < nplane; plane++) {
			setplan(plane);
			bltbcpy(&planes[plane * 40] + lskip, 1, wide, 0);
		}
		y++;
	}
	if (scrback())
		moudraw();
}
