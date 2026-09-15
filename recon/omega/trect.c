/*
 * TRECT.C - where a tile would land on screen, clipped, at 0x1764e..0x17778.
 *
 * One link a6 frame, 298 bytes.  The name is committed sldhit.c's, which
 * calls Trect(y, x, 0, img, &y1, &x1, &y2, &x2) straight after Tdraw with
 * the same first four arguments: this is the rectangle Tdraw would paint.
 * Four uncommitted sites call it too.
 *
 * It copies the tile's header out through Tlocate, scales the logical
 * corner once, moves it back by the hotspot, adds the height and the width
 * (shifted by pixshft), and clips the result to the window setclip keeps.
 * An empty rectangle comes back as four zeros; a tile that is not loaded
 * leaves the outputs untouched.
 *
 * THIS FILE SETTLED WHICH HOTSPOT WORD IS WHICH.  Trect subtracts the
 * header's word at offset 2 from y and the word at offset 4 from x, and a
 * tile flagged 8-but-not-2 keeps only the low byte of the offset-2 word.
 * So offset 2 is the hotspot ROW.  Committed tmouse.c and tfill.c had the
 * two field names the other way round; they are corrected there (the
 * bytes cannot change -- only the names moved), and all three files now
 * share one TILEHDR.  Everything in this engine is (y, x): Tdraw(y, x, ..),
 * scalexy(y, x, ..), and Tmouse's form takes the row hotspot first.
 *
 * NAMES.  Trect is sldhit.c's.  Tlocate and TILEHDR are tmouse.c's; this
 * file's agent coined Thead and THEAD for the same things and they were
 * reconciled to the committed spellings.
 *
 * A SECOND SHIFT MISCOMPILE, fixed unconditionally in c168.
 * `x + ((th_width & 0xff) << pixshft())' shifts a value that has code of
 * its own by a call.  c168 loaded the byte first and the call could then
 * destroy it.  ctshf05r is the call-first body for that case, next to
 * tfill.c's ctshf05c for an addressable left operand.  Every committed
 * module, the corpus and COMMAND.PRG rebuild identically with it in.
 *
 * BYTE-IDENTICAL: 298 bytes, 0 masked and 0 strong mismatches.  The masked
 * skeleton occurs once in the text.
 *
 * FLAGS: the base plus -Y (the header bytes masked with no ext.w), -K
 * (cmpi #8), -J (the compare in place through a0) and -@right (the shift,
 * which has code of its own, goes before x).
 */
#include "portab.h"

typedef struct {
	WORD	th_rows;			/* height, in pixels */
	WORD	th_y;			/* hot spot, y */
	WORD	th_x;			/* hot spot, x */
	BYTE	th_width;			/* width, before pixshft() */
	BYTE	th_type;
} TILEHDR;

EXTERN BYTE *Tlocate();			/* 0x15e76 -- (grp, idx, &hdr) -> tile body, 0 if none */
EXTERN VOID scalexy();			/* 0x2be24 */
EXTERN WORD pixshft();			/* 0x2a054 */
EXTERN WORD max();			/* 0x30824 */
EXTERN WORD min();			/* 0x30840 */

EXTERN WORD cliptop;			/* 0x39144 */
EXTERN WORD cliplft;			/* 0x38f86 */
EXTERN WORD clipbot;			/* 0x38f1e */
EXTERN WORD cliprgt;			/* 0x392a8 */

VOID Trect(y, x, grp, idx, y1, x1, y2, x2)
WORD y;
WORD x;
WORD grp;
WORD idx;
WORD *y1;
WORD *x1;
WORD *y2;
WORD *x2;
{
	TILEHDR th;
	WORD ye;
	WORD xe;

	if (!Tlocate(grp, idx, &th)) {
		return;
	}
	scalexy(y, x, &y, &x);
	x -= th.th_x;
	if ((th.th_type & 0xff & 10) == 8)
		y -= th.th_y & 0xff;
	else
		y -= th.th_y;
	ye = y + th.th_rows;
	xe = x + ((th.th_width & 0xff) << pixshft());
	*y1 = max(y, cliptop);
	*x1 = max(x, cliplft);
	*y2 = min(ye, clipbot);
	*x2 = min(xe, cliprgt);
	if (*y1 >= *y2 || *x1 >= *x2)
		*y1 = *y2 = *x1 = *x2 = 0;
}
