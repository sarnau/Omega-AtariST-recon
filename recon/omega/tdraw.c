/*
 * TDRAW.C - draw a tile, at 0x17144..0x1727c.
 *
 * Three link a6 frames and no tail gap, 312 bytes: Tdrawp 0x17144 (196),
 * Tdraw 0x17208 (58) and pixfrac 0x17242 (58).
 *
 * Tdraw(y, x, group, tile) is the most-referenced name in the tile library
 * -- fourteen committed modules call it.  It scales the logical corner to
 * pixels and hands off to Tdrawp, which looks the tile up, moves back by
 * the column hotspot and dispatches on the header's type byte: low nibble
 * 13 to the renderer at 0x170c0, type & 10 == 8 to the one at 0x1703a,
 * anything else to 0x16fe6, which applies the row hotspot itself.  Those
 * three renderers are below this round and are not reconstructed yet.
 * pixfrac(n) is the sub-pixel remainder of a column, n masked by the
 * current pixel shift and scaled back up; its only callers are in 0x1727c.
 *
 * THE HEADER AGAIN.  This file's agent read the header independently of
 * trect.c's and put the row hotspot at +2 and the column at +4 -- the same
 * answer, which is the second confirmation of the field names tmouse.c and
 * tfill.c were corrected to.
 *
 * NAMES.  Tdraw is fourteen committed callers'.  Tdrawp and pixfrac are
 * COINED.  The three renderers are declared under provisional names --
 * Tdrawn 0x16fe6, Tdraw8 0x1703a, Tdraw13 0x170c0 -- and follow whatever
 * their own file calls them.  This agent coined Tfind and struct tilhdr for
 * the committed Tlocate and TILEHDR; reconciled.  Tlocate is declared
 * BYTE *, as in tmouse.c and tfill.c: trect.c and this file both build
 * byte-identically either way, so all four tile files now agree.
 *
 * BYTE-IDENTICAL: 312 bytes, 0 masked and 0 strong mismatches.  Each
 * function's masked skeleton, and the module's, occurs once in the text.
 *
 * FLAGS: the base plus -Y -K -@bopnrv -@adrnr -@relvh -@idxadd -@cvtchar
 * -@vextop and the new -@shfvh.
 * NEW FLAG -@shfvh: pixfrac's `value << (3 - pixshft())' has a call inside
 * the shift COUNT.  Stock c168 lets that call destroy the value being
 * shifted -- the third shift miscompile in this library, the other two
 * being tfill.c's and trect.c's.  ctshf09m saves the value across the call.
 * The same patch widens two existing flags: -@cvtchar now also applies to
 * ct_bopnrv, and -B also covers the address -@idxadd builds in a data
 * register.  Every committed module rebuilds identically with all three.
 */
#include "portab.h"

EXTERN BYTE *Tlocate();			/* 0x15e76 -- (group, tile, &hdr): copy the header, return the data */
EXTERN VOID Tdrawn();			/* 0x16fe6 -- (y, x, &hdr, data, tile) */
EXTERN VOID Tdraw8();			/* 0x1703a -- (y, x, &hdr, data, group) */
EXTERN VOID Tdraw13();			/* 0x170c0 -- (y, x, &hdr, data, group) */
EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN WORD pixshft();			/* 0x2a054 */

EXTERN BYTE pixmask[];			/* 0x32b4a -- 1, 3, 7, 15 */

typedef struct {
	WORD	th_rows;			/* height, in pixels */
	WORD	th_y;			/* hot spot, y */
	WORD	th_x;			/* hot spot, x */
	BYTE	th_width;			/* width, before pixshft() */
	BYTE	th_type;
} TILEHDR;

VOID Tdrawp(y, x, group, tile)
WORD	y;
WORD	x;
BYTE	group;
BYTE	tile;
{
	TILEHDR h;
	BYTE	*data;

	if ((data = Tlocate(group, tile, &h)) == 0) {
		return;
	}
	x -= h.th_x;
	if (((h.th_type & 0xff) & 15) == 13)
		Tdraw13(y, x, &h, data, group);
	else if (((h.th_type & 0xff) & 10) == 8)
		Tdraw8(y, x, &h, data, group);
	else
		Tdrawn(y, x, &h, data, tile);
}

VOID Tdraw(y, x, group, tile)
WORD	y;
WORD	x;
WORD	group;
WORD	tile;
{
	scalexy(y, x, &y, &x);
	Tdrawp(y, x, group, tile);
}

WORD pixfrac(n)
WORD	n;
{
	return ((n & pixmask[pixshft()]) << (3 - pixshft()));
}
