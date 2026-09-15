/*
 * TFILL.C - fill a rectangle with a pattern tile, at 0x17778..0x17970.
 *
 * One link a6 frame, 504 bytes, directly below committed tmouse.c.
 *
 * NOTHING CALLS IT.  No longword in text or data equals 0x17778, no 16-bit
 * pc-relative displacement anywhere lands on it (every even offset was
 * checked, which covers bsr.w and every d(pc) mode), no bsr.s reaches it,
 * and the word 0x7778 appears in no offset table.  Every call into this
 * part of the text is an absolute jsr.  It is dead code -- but plainly
 * tile-library code, so it is kept with the library.
 *
 * Tfill(y1, x1, y2, x2, group, tile) scales both corners to pixels, looks
 * the tile up, hides the mouse if the screen needs it, and for each bit
 * plane pattern-fills the rectangle.  A tile of sixteen rows or fewer is
 * one 16-word pattern per plane repeated down the whole height; a taller
 * one is a cap of up to sixteen rows followed by a repeating body, the cap
 * drawn once and the body filling the rest.
 *
 * NAMES.  Tfill is COINED on the library's T prefix; no string attests it.
 * Tlocate and TILEHDR are committed tmouse.c's.
 *
 * A COMPILER BUG, fixed unconditionally in c168 for this file.  The
 * original evaluates `x2 >> pixshft()' as the call first, its result moved
 * aside, then x2 loaded and shifted by it.  c168's shift table ended in
 * ctshf02, which loads the left operand first -- and the call then
 * destroys it, emitting asr d0,d0: wrong code, not a revision difference.
 * ctshf05c is the call-first body, the same hole ct_eqshcall already
 * closed for op=.  The shape occurs five times in the image, three here and
 * two at 0x1727c.  Every committed module and the corpus rebuild
 * identically with the fix in.
 *
 * SOURCE FORM PINNED BY A BYTE.  pat is BYTE * with `* 2' written out: as
 * WORD * the scale of 16 comes out asl #4; asl #1 where the image has asl #5.
 *
 * BYTE-IDENTICAL: 504 bytes, 0 masked and 0 strong mismatches.  The masked
 * skeleton occurs once in the text.
 *
 * FLAGS: the base plus -X, numplan()'s result to d1 for the loop compare --
 * tmouse.c's reason for the same flag.
 */
#include "portab.h"

typedef struct {
	WORD th_rows;
	WORD th_y;		/* hotspot row -- Trect subtracts it from y */
	WORD th_x;		/* hotspot column */
	BYTE th_width;
	BYTE th_type;
} TILEHDR;

EXTERN VOID scalexy();			/* 0x2be24 */
EXTERN BYTE *Tlocate();			/* 0x15e76 */
EXTERN BYTE scrback();			/* 0x29f0c */
EXTERN VOID mouhide();			/* 0x2b7e4 */
EXTERN WORD min();			/* 0x30840 */
EXTERN VOID setplan();			/* 0x2a08a */
EXTERN VOID drwmove();			/* 0x2a0e6 */
EXTERN WORD pixshft();			/* 0x2a054 */
EXTERN VOID drwpat();			/* 0x2a316 */
EXTERN WORD numplan();			/* 0x2a060 */
EXTERN VOID moudraw();			/* 0x2b886 */

VOID Tfill(y1, x1, y2, x2, group, tile)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
WORD group;
WORD tile;
{
	TILEHDR hdr;
	BYTE *pat;
	WORD plane;
	WORD rows;

	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	if (y2 <= y1 || x2 <= x1)
	{
		return;
	}
	if (!(pat = Tlocate(group, tile, &hdr)))
	{
		return;
	}
	x2 -= x1;
	y2 -= y1;
	if (scrback())
		mouhide(y1, x1, y2, x2);
	if (hdr.th_rows > 16)
	{
		rows = min(hdr.th_rows - 16, 16);
		for (plane = 0; plane < numplan(); plane++)
		{
			setplan(plane);
			drwmove(y1, x1);
			drwpat(rows, x2 >> pixshft(), pat + plane * hdr.th_rows * 2, 0);
			if (y2 > rows)
				drwpat(y2 - rows, x2 >> pixshft(),
					pat + plane * hdr.th_rows * 2 + rows * 2, 0);
		}
	}
	else
	{
		for (plane = 0; plane < numplan(); plane++)
		{
			setplan(plane);
			drwmove(y1, x1);
			drwpat(y2, x2 >> pixshft(), pat + plane * 32, 0);
		}
	}
	if (scrback())
		moudraw();
}
