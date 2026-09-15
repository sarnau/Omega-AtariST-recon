/*
 * TDRAWN.C - UNFINISHED.  The three tile renderers Tdrawp dispatches to, at
 * 0x16fe6..0x17144.  NOT BYTE-IDENTICAL, NOT IN THE BUILD.
 *
 * Kept in recon/wip/ rather than the scratchpad so the work survives; it is
 * not in the Makefile and not counted in coverage.
 *
 * STATUS: 344 bytes against 350, 131 masked mismatches, built with the base
 * flags plus -Y -M.
 *   Tdraw8   0x1703a  134  EXACT (0 masked, 0 strong) -- but only with a c168
 *                          rule that exists nowhere but in one agent's private
 *                          toolchain and is NOT installed: under -P, a -Y byte
 *                          mask as the right operand of add or sub compiled
 *                          into d3.  y + (p.p_y & 0xff) is move.b -3(a6),d3 /
 *                          and #255,d3 / add d3,d0 in the image, once in the
 *                          whole text.  It was switched on by an environment
 *                          variable, not a named flag, and needs a real name.
 *                          Forced on, 312 committed objects did not change.
 *   Tdrawn   0x16fe6   84  82 bytes: the rows argument is pushed as
 *                          move (a0),d0 / move d0,-(sp) where we emit
 *                          move (a0),-(sp).  That shape occurs only here in the
 *                          image; plain move (a0),-(sp) occurs 16 times.  About
 *                          25 source forms of h->th_rows all push directly.
 *   Tdraw13  0x170c0  132  128 bytes: both word adds come out as
 *                          move -4(a6),d1 / add d1,d0 where we add in place.
 *                          That load-then-add shape occurs nowhere else, and
 *                          Tdraw8's identical x + p.p_x IS added in place -- so
 *                          no per-file flag can explain it; the source or its
 *                          types must differ between the two functions.
 *
 * What was exhausted: every single named and letter flag, 435 pairs of 30
 * likely flags, dropping each base flag, the c068 flags, and all 145 CG
 * flag lines in the Makefile, against the three residuals.
 *
 * WHAT THE CODE DOES is settled even where the bytes are not.  Tdrawn moves
 * back by the row hotspot and hands the tile to Trender.  Tdraw8 and Tdraw13
 * draw composite tiles: th_y holds a count in its high byte and a y offset in
 * its low byte, and each pass copies one record -- {BYTE tile, BYTE dy, WORD
 * dx} for Tdraw8, {BYTE tile, BYTE pad, WORD dy, WORD dx} for Tdraw13 -- and
 * draws that tile through Tdrawp.  The bytes confirm tdraw.c's provisional
 * names and signatures for all three, so tdraw.c needs no change.
 *
 * Names reconciled for the tree as it now stands: the renderer at 0x16b72 is
 * committed trender.c's Trender (this source first called it Tunpack).
 */
#include "portab.h"

EXTERN VOID Tdrawp();			/* 0x17144 -- tdraw.c */
EXTERN VOID Trender();			/* 0x16b72 */
EXTERN VOID memmove_src2dest();		/* 0x30894 */

typedef struct {
	WORD	th_rows;			/* height, in pixels */
	WORD	th_y;			/* hot spot, y */
	WORD	th_x;			/* hot spot, x */
	BYTE	th_width;			/* width, before pixshft() */
	BYTE	th_type;
} TILEHDR;

VOID Tdrawn(y, x, h, data, tile)
WORD	y;
WORD	x;
TILEHDR	*h;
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
TILEHDR	*h;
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
TILEHDR	*h;
BYTE	*data;
BYTE	group;
{
	struct {
		BYTE	p_tile;
		BYTE	p_pad;
		WORD	p_y;
		WORD	p_x;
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
