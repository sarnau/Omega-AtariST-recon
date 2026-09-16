/*
 * FILLREC.C - the clipped rectangle fill, at 0x29626.
 *
 * Everything that paints a box goes through here: fillrec(y1, x1, y2, x2,
 * colour), with the corners in the logical coordinates scalexy() converts and
 * the rectangle trimmed to the clipping window.  colour is a plane mask --
 * bit n says plane n is set -- with 0x80 meaning exclusive-or rather than
 * replace, so 129 is the XOR highlight the roster and slider code draws with.
 *
 * The two tables at 0x352e4 and 0x35304 are the edge masks, sixteen words
 * each and referenced from nowhere else in the image.  They are defined
 * in scrinit.c all the same: they lie in front of ldfont.c's "FON", and
 * this module's .data would come after it.  COINED: fllmask and flrmask
 * (they were static lftmask and rgtmask here, tblit.c's names for
 * 0x32b0a). fllmask[n] has bits n..15 set, flrmask[n] bits 0..n-1.  The
 * span is then a left part word, nwords whole words and a right part
 * word, and xoff is the distance from the left word to the first whole
 * one -- 16, or 0 when the left mask is solid and the word joins the
 * middle run.  A span inside one word has a negative nwords: the two
 * masks are intersected, the right one is dropped and the middle run is
 * empty.
 *
 * In a screen mode with fewer than four planes a colour whose bits all fall
 * off the end would draw nothing, so it is folded back onto the planes that
 * exist: any non-zero colour keeps bit 0 in monochrome, and in medium
 * resolution one with neither of the low two bits gets both.
 *
 * The middle run is the one that can use the fast primitives: boxfill() reads
 * and writes, blkclr() clears every plane at once (hence the plane == 0
 * guard, which does the other three too) and drwfill() stores a word.  The
 * two edges always go through boxfill, whose mask keeps the pixels outside
 * the rectangle -- ~edge to replace, -1 to exclusive-or.
 *
 * scrshow says the page being drawn into is the one on display, so the cursor
 * has to come off it first; the local keeps the answer because moudraw() at
 * the end has to pair with the mouhide() at the start whatever happens in
 * between.  y2 is turned into the height before that call, which is why the
 * third argument adds y1 back.
 *
 * Flags: -c for the char local at -7, -K for cmpi.w against a register, -X
 * for the plane count compared straight out of numplan(), -8 for the register
 * variables built in place and -Q for the ?: arguments.  Three more rows this
 * module is the first to need are in the report: -@adoptld, -@ldzmov and
 * -@asgcc.
 */
#include "portab.h"

EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN VOID mouhide();			/* 0x2b7e4 -- lift the cursor off a rectangle */
EXTERN VOID moudraw();			/* 0x2b886 -- and put it back */
EXTERN WORD numplan();			/* 0x2a060 -- planes in the current mode */
EXTERN VOID setplan();			/* 0x2a08a */
EXTERN VOID drwmove();			/* 0x2a0e6 -- drawadr = (y, x) */
EXTERN VOID boxfill();			/* 0x2aafc -- one plane, read and write */
EXTERN VOID blkclr();			/* 0x2a248 -- every plane, cleared */
EXTERN VOID drwfill();			/* 0x2a2ae -- one plane, stored */

EXTERN BYTE ismono;			/* 0x38f8a */
EXTERN BYTE iscolor;			/* 0x392a6 */
EXTERN BYTE scrshow;			/* 0x36fbc -- scrdraw is the shown page */

EXTERN WORD cliptop;			/* 0x39144 */
EXTERN WORD cliplft;			/* 0x38f86 */
EXTERN WORD clipbot;			/* 0x38f1e */
EXTERN WORD cliprgt;			/* 0x392a8 */

EXTERN WORD fllmask[];			/* 0x352e4 -- scrinit.c */
EXTERN WORD flrmask[];			/* 0x35304 -- scrinit.c */

VOID fillrec(y1, x1, y2, x2, colour)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
BYTE colour;
{
	register WORD lmask;
	register WORD rmask;
	register WORD bits;
	WORD nwords;
	WORD plane;
	WORD xoff;
	BYTE hidden;

	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	if (y1 < cliptop)
		y1 = cliptop;
	if (x1 < cliplft)
		x1 = cliplft;
	if (y2 > clipbot)
		y2 = clipbot;
	if (x2 > cliprgt)
		x2 = cliprgt;
	if (y1 >= y2 || x1 >= x2)
	{
		return;
	}
	lmask = fllmask[x1 & 15];
	rmask = flrmask[x2 & 15];
	nwords = (x2 >> 4) - (x1 >> 4) - 1;
	x1 &= ~15;
	x2 &= ~15;
	xoff = 16;
	y2 -= y1;
	if (nwords < 0)
	{
		nwords = 0;
		lmask &= rmask;
		rmask = 0;
	}
	if (lmask == -1)
	{
		xoff = 0;
		nwords++;
	}
	if (ismono)
	{
		if (colour)
			colour |= 1;
	}
	else if (!iscolor && colour && !(colour & 3))
		colour |= 3;
	if (hidden = scrshow)
		mouhide(y1, x1, y2 + y1, x2);
	for (plane = 0; plane < numplan(); plane++)
	{
		bits = (colour >> plane) & 1 ? -1 : 0;
		setplan(plane);
		drwmove(y1, x1);
		if (xoff)
			boxfill(bits & lmask, (colour & 0x80) ? -1 : ~lmask,
				y2, 2);
		if (nwords > 0)
		{
			drwmove(y1, x1 + xoff);
			if (colour & 0x80)
				boxfill(bits, -1, y2, nwords + nwords);
			else if (colour == 0)
			{
				if (plane == 0)
					blkclr(y2, nwords + nwords);
			}
			else
				drwfill(y2, nwords + nwords, bits);
		}
		if (rmask)
		{
			drwmove(y1, x2);
			boxfill(bits & rmask, (colour & 0x80) ? -1 : ~rmask,
				y2, 2);
		}
	}
	if (hidden)
		moudraw();
}
