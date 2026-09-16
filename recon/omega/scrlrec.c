/*
 * SCRLREC.C - the rectangle scroller at 0x29a5a, 772 bytes.
 *
 * scrlrec() takes a rectangle in the logical coordinate system scalexy()
 * understands and an offset in the relative form scalrel() understands, and
 * slides the rectangle's contents by that offset with one cpyrect().  A
 * positive dy moves the picture up and a positive dx moves it left, so the
 * source corner is the far one and the strip left behind is at the bottom
 * and the right; negative offsets do the mirror, and the copy then has to
 * run bottom-up, which is what negating linewds does.  A colour of -1 keeps
 * the vacated strips as they were; anything else fills them with fillrec().
 *
 * Both offsets are converted the long way round: scalrel() adds the scaled
 * offset to the already-scaled origin, and the origin is subtracted off
 * again, because that is the only routine that understands the relative
 * encoding.
 *
 * The 16-pixel dance is the four-plane screen.  A plane group holds 16
 * pixels and cpyrect() moves whole groups, so the two ends have to be
 * handled a byte at a time: lpart says the first group's right half is all
 * that is wanted, rpart says the last group's left half is, and each costs
 * a word out of the middle.  wds ends up as the byte count of the whole-word
 * middle across all four planes -- the half-open span rounded up to a group,
 * times four -- and both x corners are pulled back to a group boundary.  In
 * two colours there are no groups to straddle and both flags stay clear.
 *
 * Locals: the frame proves ten, and two of them -- the word after src and
 * the byte before lpart -- are never referenced.  They are what makes
 * link a6,#-20 out of sixteen bytes of live locals, and the names here are
 * guesses; only their sizes and their places in the order are evidence.
 *
 * Flags: -c for the one-byte char locals (link a6,#-20 with rpart at -19
 * needs it), -K for cmpi.w #8,d0, and as68 -g for the forward bra at
 * 0x29c2c, which is a byte branch only once it has been shortened.
 * -@bconst is new: see the report.
 */
#include "portab.h"

EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN VOID scalrel();			/* 0x2c0ba, the same for a relative pair */
EXTERN VOID mouhide();			/* 0x2b7e4 -- lift the cursor off this rectangle */
EXTERN VOID setplan();			/* 0x2a08a -- select the bit plane to draw in */
EXTERN VOID drwmove();			/* 0x2a0e6 -- fold (y,x) into drawadr */
EXTERN VOID cpyrect();			/* 0x29904, the raster block move */
EXTERN VOID moudraw();			/* 0x2b886 -- put the cursor back */
EXTERN VOID fillrec();			/* 0x29626, the solid rectangle */

EXTERN BYTE iscolor;			/* 0x392a6 -- low-resolution 4-plane colour screen */
EXTERN UWORD linewds;			/* 0x390ce -- words per scan line */
EXTERN LONG drawadr;			/* 0x3af80 -- where drwmove() left the draw address */

VOID scrlrec(y1, x1, y2, x2, dy, dx, color)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
WORD dy;
WORD dx;
WORD color;
{
	LONG src;
	WORD ht;
	WORD sy;
	WORD sx;
	WORD dsty;
	WORD dstx;
	WORD wds;
	BYTE mpart;
	BYTE lpart;
	BYTE rpart;

	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	scalrel(y1, x1, dy, dx, &dy, &dx);
	dy -= y1;
	dx -= x1;
	if (dx > 0)
	{
		sx = x1 + dx;
		dstx = x1;
		wds = (x2 - sx) >> 3;
	}
	else
	{
		sx = x1;
		dstx = x1 - dx;
		wds = (x2 - dstx) >> 3;
	}
	if (iscolor)
	{
		if (x1 & 8)
		{
			lpart = -1;
			wds--;
		}
		else
			lpart = 0;
		if ((x2 & 15) > 8)
		{
			wds++;
			x2 = (x2 | 15) + 1;
		}
		if (x2 & 15)
		{
			rpart = -1;
			wds--;
		}
		else
			rpart = 0;
		wds = ((wds + 1) & ~1) << 2;
		sx &= ~15;
		dstx &= ~15;
	}
	else
		lpart = rpart = 0;
	mouhide(y1, x1, y2, x2);
	setplan(0);
	if (dy > 0)
	{
		sy = y1 + dy;
		dsty = y1;
		drwmove(sy, sx);
		src = drawadr;
		drwmove(dsty, dstx);
		cpyrect(src, drawadr, y2 - sy, wds, linewds, lpart, rpart);
	}
	else
	{
		sy = y2 + dy - 1;
		dsty = y2 - 1;
		drwmove(sy, sx);
		src = drawadr;
		drwmove(dsty, dstx);
		cpyrect(src, drawadr, sy - y1 + 1, wds, -linewds, lpart, rpart);
	}
	moudraw();
	if (color >= 0)
	{
		if (dy > 0)
			fillrec(y2 - dy, x1, y2, x2, color);
		else
			fillrec(y1, x1, y1 - dy, x2, color);
		if (dx > 0)
			fillrec(y1, x2 - dx, y2, x2, color);
		else
			fillrec(y1, x1, y2, x1 - dx, color);
	}
}
