/*
 * CPYRECT.C - the raster block move at 0x29904.
 *
 * Copies ht rows of a 4-plane interleaved bitmap from src to dest, both
 * pointing at a 16-pixel group boundary and both advanced by lwds words
 * per row.  wds is the byte count of the whole-word middle; the two flags
 * add the half-groups at the ends, lpart the low byte of each of the four
 * plane words of the leading group (its right 8 pixels) and rpart the high
 * byte of each of the four plane words of the trailing group (its left 8).
 * Byte stepping needs pointers of its own because all four address
 * registers are already spoken for.
 */
#include "portab.h"
#include "cpyrect.h"

VOID cpyrect(src, dest, ht, wds, lwds, lpart, rpart)
register WORD *src;
register WORD *dest;
WORD ht;
WORD wds;
WORD lwds;
BYTE lpart;
BYTE rpart;
{
	register WORD *sp;
	register WORD *dp;
	register LONG off;
	register WORD cnt;
	BYTE *bs;
	BYTE *bd;

	wds = wds >> 1;
	--wds;
	off = lwds;
	while (--ht >= 0)
	{
		sp = src;
		dp = dest;
		if (lpart)
		{
			bs = (BYTE *)sp;
			bd = (BYTE *)dp;
			bs++;
			bd++;
			*bd++ = *bs++;
			bs++;
			bd++;
			*bd++ = *bs++;
			bs++;
			bd++;
			*bd++ = *bs++;
			bs++;
			bd++;
			*bd++ = *bs++;
			sp = (WORD *)bs;
			dp = (WORD *)bd;
		}
		cnt = wds;
		do
		{
			*dp++ = *sp++;
		} while (--cnt != -1);
		if (rpart)
		{
			bs = (BYTE *)sp;
			bd = (BYTE *)dp;
			*bd++ = *bs++;
			bs++;
			bd++;
			*bd++ = *bs++;
			bs++;
			bd++;
			*bd++ = *bs++;
			bs++;
			bd++;
			*bd++ = *bs++;
		}
		src += off;
		dest += off;
	}
}
