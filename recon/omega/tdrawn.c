/*
 * TDRAWN.C - the three tile renderers Tdrawp dispatches to, at
 * 0x16fe6..0x17144.
 *
 * Three link a6 frames and no tail gap, 350 bytes: Tdrawn 0x16fe6 (84),
 * Tdraw8 0x1703a (134) and Tdraw13 0x170c0 (132).  Between committed
 * trender.c (0x16b72) and tdraw.c (0x17144).  Rebuilt from
 * recon/wip/tdrawn.c, whose three residuals are resolved here.
 *
 * NAMES.  tdraw.c's provisional Tdrawn, Tdraw8 and Tdraw13, and its
 * signatures, are confirmed by the bytes; Trender is trender.c's.
 *
 * Tdrawn moves back by the row hotspot and hands the tile to Trender.
 * Tdraw8 and Tdraw13 draw composite tiles: th_y holds a count in its high
 * byte and a y offset in its low byte, and each pass copies one record --
 * {BYTE tile, BYTE dy, WORD dx} for Tdraw8, {BYTE tile, BYTE pad, WORD dy,
 * WORD dx} for Tdraw13 -- and draws that tile through Tdrawp.
 *
 * WHOLE-WORD BIT FIELDS.  Two of the three shapes the wip file could not
 * reach -- move (a0),d0 / move d0,-(sp) for the rows push at 0x17024, and
 * move -2(a6),d1 / add d1,d0 (and -4) for Tdraw13's adds at 0x17118 and
 * 0x17124 -- occur nowhere else in the image.  Both are what a field read
 * compiles to when its extraction is kept as a node: the operand is then
 * neither an INDR nor a symbol, so it is loaded before it is pushed or
 * added, and a shift by 0 emits nothing (ctshft00).  So th_rows, and
 * Tdraw13's p_y and p_x, are declared as 16-bit fields.  The stock c168
 * folds the zero shift away; the new -@bfzero keeps it.  Tdraw8's x + p.p_x
 * adds in place, so its p_x is a plain WORD.
 *
 * BYTE-IDENTICAL: 350 bytes, 0 masked and 0 strong mismatches.  Each
 * function's masked skeleton, and the module's, occurs once in the text.
 * No .data.
 *
 * FLAGS: c168 base plus -Y -M -P and the new -@bfzero and -@scrmask;
 * c068 -s; as68 -j -k -q -r -m -g.
 *   -@bfzero   a whole-word bit field at bit 0 keeps its zero shift.
 *   -@scrmask  under -P, y + (p.p_y & 0xff) compiles the -Y byte mask into
 *              the scratch register: move.b -3(a6),d3 / and #255,d3 /
 *              add d3,d0 at 0x1709c, the one such site in the text.
 * Under trender.c's -@right Tdraw13's two adds take the field first, so
 * this file and trender.c do not share a command line.
 */
#include "portab.h"
#include "string.h"

EXTERN VOID Tdrawp();			/* 0x17144 -- tdraw.c */
EXTERN VOID Trender();			/* 0x16b72 */

typedef struct {
	UWORD	th_rows : 16;		/* height, in pixels -- see above */
	WORD	th_y;			/* hot spot, y */
	WORD	th_x;			/* hot spot, x */
	BYTE	th_width;			/* width, before pixshft() */
	BYTE	th_type;
} TILEBF;			/* tile.h's TILEHDR, with th_rows a bit field */

VOID Tdrawn(y, x, h, data, tile)
WORD	y;
WORD	x;
TILEBF	*h;
BYTE	*data;
BYTE	tile;
{
	WORD	w;

	y -= h->th_y;
	w = h->th_width & 0xff;
	Trender(data, h->th_rows, w, y, x, h->th_type & 0xff);
}

VOID Tdraw8(y, x, h, data, group)
WORD	y;
WORD	x;
TILEBF	*h;
BYTE	*data;
BYTE	group;
{
	struct {
		BYTE	p_tile;
		BYTE	p_y;
		WORD	p_x;
	} p;
	WORD	n;

	y -= h->th_y & 0xff;
	n = (h->th_y >> 8) & 0xff;
	while (--n >= 0) {
		memmove_src2dest(data, &p, 4);
		data += 4;
		Tdrawp(y + (p.p_y & 0xff), x + p.p_x, group, p.p_tile & 0xff);
	}
}

VOID Tdraw13(y, x, h, data, group)
WORD	y;
WORD	x;
TILEBF	*h;
BYTE	*data;
BYTE	group;
{
	struct {
		BYTE	p_tile;
		BYTE	p_pad;
		UWORD	p_y : 16;		/* see above */
		UWORD	p_x : 16;
	} p;
	WORD	n;

	y -= h->th_y & 0xff;
	n = (h->th_y >> 8) & 0xff;
	while (--n >= 0) {
		memmove_src2dest(data, &p, 6);
		data += 6;
		Tdrawp(y + p.p_y, x + p.p_x, group, p.p_tile & 0xff);
	}
}
