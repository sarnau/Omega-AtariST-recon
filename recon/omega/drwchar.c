/*
 * DRWCHAR.C - the glyph plotter, at 0x29172.
 *
 * One character of OMEGA.FON onto the page being drawn into, in whichever of
 * the three screen modes is up, and the width it advanced by -- the caller at
 * 0x15b34, doprnt's character sink, adds the result to its own column.
 *
 * The glyph is sixteen rows of one byte.  c & 0x7f - 32 picks it; a code below
 * 32 reaches the upper 32 glyphs ldfont only read if the file carried them, so
 * fontext gates it and a code below 32 without them draws a blank.
 *
 * ismono is 640x400 and one plane: the row is 80 bytes, every one of the
 * sixteen rows is used, and dblbits stretches the byte to sixteen pixels.  An
 * odd byte address cannot take a word store, hence the two halves of the
 * pattern written a byte at a time.  iscolor is 320x200 and four planes: the
 * eight odd rows of the glyph are used unstretched, and the pattern goes
 * through the four masks plnmask worked out.  Neither is medium resolution --
 * 640x200, two planes -- which stretches like mono and masks like low, and
 * whose sixteen pixels straddle two four-byte plane groups when x has bit 3.
 *
 * gray is the half-tone: 0x5555 alternating with its complement row by row,
 * OR'd into the pattern in mono, where the pattern is the ink, and AND'ed with
 * it in colour, where the mask decides.  The colour branches keep the last
 * colour byte in lastclr so the four plnmask calls only happen when it moves.
 *
 * Flags: the group baseline plus -M -P -K -Z -Y, and three flags this module
 * is the first to need -- -@xorop, -@asgnar and -@callspl; see the report.
 * -@asgcc is for `if (hid = scrshow)'.  c068 takes -c: hid lives at -1.
 */
#include "portab.h"

EXTERN VOID mouhide();			/* 0x2b7e4 */
EXTERN VOID moudraw();			/* 0x2b886 */
EXTERN UWORD dblbits();			/* 0x2a8aa */
EXTERN VOID plnmask();			/* 0x295c4 */

EXTERN BYTE fontdat[];			/* 0x34ac2 */
EXTERN BYTE fontext;			/* 0x352e2 */
EXTERN BYTE ismono;			/* 0x38f8a */
EXTERN BYTE iscolor;			/* 0x392a6 */
EXTERN BYTE scrshow;			/* 0x36fbc */
EXTERN LONG scrdraw;			/* 0x39270 */
EXTERN WORD lastclr;			/* 0x34ac0 */
EXTERN UWORD mask0;			/* 0x36fbe */
EXTERN UWORD mask1;			/* 0x36fc0 */
EXTERN BYTE mask2;			/* 0x36fc2 */
EXTERN BYTE mask3;			/* 0x36fc4 */
EXTERN UWORD xorv0;			/* 0x36fe8 */
EXTERN UWORD xorv1;			/* 0x36fea */
EXTERN BYTE xorv2;			/* 0x36fec */
EXTERN BYTE xorv3;			/* 0x36fee */

WORD drwchar(y, x, c, colors, gray)
WORD y;
WORD x;
BYTE c;
BYTE colors;
BYTE gray;
{
	register WORD *wp;
	register BYTE *fp;
	register BYTE *dp;
	register UWORD xorv;
	register UWORD w;
	register UWORD gmask;
	register WORD cnt;
	BYTE hid;

	if (hid = scrshow)
		mouhide(y, x, y + (ismono ? 16 : 8), x + (iscolor ? 8 : 16));
	c &= 0x7f;
	if (c < 32)
	{
		if (fontext)
			c += 96;
		else
			c = 0;
	}
	else
		c -= 32;
	fp = &fontdat[c << 4];
	if (ismono)
	{
		dp = (BYTE *) scrdraw;
		dp += y * 80 + (x >> 3);
		if (colors & 0xf0)
			xorv = -1;
		else
			xorv = 0;
		if (gray)
			gmask = 0x5555;
		else
			gmask = 0;
		cnt = 16;
		if (x & 8)
		{
			while (--cnt >= 0)
			{
				w = dblbits(*fp++) ^ xorv | gmask;
				*dp++ = w >> 8;
				*dp = w;
				dp += 79;
				if (gmask)
					gmask = ~gmask;
			}
		}
		else
		{
			wp = (WORD *) dp;
			while (--cnt >= 0)
			{
				*wp = dblbits(*fp++) ^ xorv | gmask;
				wp += 40;
				if (gmask)
					gmask = ~gmask;
			}
		}
	}
	else if (iscolor)
	{
		fp++;
		dp = (BYTE *) scrdraw;
		dp += y * 160 + ((x >> 1) & -8) + ((x & 8) ? 1 : 0);
		if (colors != lastclr)
		{
			plnmask(&mask0, &xorv0, colors, 1);
			plnmask(&mask1, &xorv1, colors, 2);
			plnmask(&mask2, &xorv2, colors, 4);
			plnmask(&mask3, &xorv3, colors, 8);
			lastclr = colors;
		}
		cnt = 8;
		while (--cnt >= 0)
		{
			*dp = *fp & 0xff & mask0 ^ xorv0;
			dp += 2;
			*dp = *fp & 0xff & mask1 ^ xorv1;
			dp += 2;
			*dp = *fp & mask2 ^ xorv2;
			dp += 2;
			*dp = *fp & mask3 ^ xorv3;
			dp += 154;
			fp += 2;
		}
	}
	else
	{
		fp++;
		dp = (BYTE *) scrdraw;
		dp += y * 160 + ((x >> 2) & -2);
		if (colors != lastclr)
		{
			plnmask(&mask0, &xorv0, colors, 1);
			plnmask(&mask1, &xorv1, colors, 2);
			lastclr = colors;
		}
		if (gray)
			gmask = 0x5555;
		else
			gmask = -1;
		cnt = 8;
		if (x & 8)
		{
			dp--;
			while (--cnt >= 0)
			{
				w = dblbits(*fp) & gmask;
				xorv = w & mask0 ^ xorv0;
				*dp = xorv >> 8;
				dp += 3;
				*dp = xorv;
				xorv = w & mask1 ^ xorv1;
				dp--;
				*dp = xorv >> 8;
				dp += 3;
				*dp = xorv;
				dp += 155;
				fp += 2;
				if ((gmask & 3) != 3)
					gmask = ~gmask;
			}
		}
		else
		{
			wp = (WORD *) dp;
			while (--cnt >= 0)
			{
				w = dblbits(*fp) & gmask;
				*wp++ = w & mask0 ^ xorv0;
				*wp = w & mask1 ^ xorv1;
				wp += 79;
				fp += 2;
				if ((gmask & 3) != 3)
					gmask = ~gmask;
			}
		}
	}
	if (hid)
		moudraw();
	return (iscolor ? 8 : 16);
}
