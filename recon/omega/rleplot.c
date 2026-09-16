/*
 * RLEPLOT.C - the clipped compiled-shape blitter at 0x2a4c8.
 *
 * One function, 970 bytes.  It draws a two-stream compiled shape straight to
 * the screen through drwbyte(), the byte-exact draw address, and clips it on
 * all four sides as it goes: skip rows of the shape before the first drawn
 * one, draw rows of it, and within each row consume left columns before the
 * wide that are actually written.
 *
 * mp is the opcode stream and sp the pixel stream.  An opcode's low six bits
 * are a run length and the top two say what the run is:
 *
 *	0xC0 | n	n literal bytes, copied from sp
 *	0x80 | n	one byte from sp, repeated n times
 *	0x40 | n	n masked bytes: the mask comes inline from mp and the
 *			pixels from sp, so the run is 2n stream bytes
 *	0x00 | n	n transparent bytes -- the destination is stepped over
 *	0x00		end of row
 *
 * Each row is walked three times: once to consume the left clip, once to
 * draw, and once to run the opcodes out to the row's terminator.  The first
 * and third loops are the same text twice, which is why the function opens
 * and closes with identical 84-byte blocks.  The draw loop is entered on the
 * opcode the left-clip loop broke out of, with its count already reduced by
 * whatever the clip ate, and it breaks out the moment the width runs out.
 *
 * dp walks plane 0 of the interleaved ST screen: two bytes to a word, then
 * nplanes+nplanes-2 to reach the same plane in the next word, which is zero
 * in monochrome and six with four planes.  save is a LONG rather than a
 * pointer -- the row advance is long arithmetic in a data register, and the
 * linewds widening is a mask rather than a clear, which is what pins it.
 *
 * Flags: the baseline plus -M.  Three codegen differences remain, all of them
 * c168's and none reachable from the source; patching them into the .s makes
 * the object byte-identical at all 970 bytes.  See the report.
 */
#include "portab.h"

EXTERN BYTE *drwbyte();			/* 0x2a1cc */

EXTERN UWORD nplanes;			/* 0x3922c */
EXTERN UWORD linewds;			/* 0x390ce */

VOID rleplot(skip, rows, left, wide, mp, sp)
WORD skip;
WORD rows;
WORD left;
WORD wide;
register BYTE *mp;
register BYTE *sp;
{
	LONG save;
	register BYTE c;
	register BYTE b;
	register WORD w;
	register WORD n;
	register BYTE *dp;

	while (--skip >= 0)
	{
		while ((BYTE)-1)
		{
			c = *mp++;
			if (c & 0x80)
			{
				if (c & 0x40)
					sp += c & 0x3f;
				else
					sp++;
			}
			else
			{
				if (c & 0x40)
				{
					c &= 0x3f;
					mp += c;
					sp += c;
				}
				else if (!c)
				{
					break;
				}
			}
		}
	}
	dp = drwbyte();
	while (--rows >= 0)
	{
		save = dp;
		w = left;
		while ((BYTE)-1)
		{
			c = *mp++;
			n = c & 0x3f;
			if (c & 0x80)
			{
				if (c & 0x40)
				{
					if (n > w)
					{
						sp += w;
						n -= w;
						break;
					}
					else
					{
						sp += n;
						w -= n;
					}
				}
				else
				{
					if (n > w)
					{
						n -= w;
						break;
					}
					else
					{
						sp++;
						w -= n;
					}
				}
			}
			else
			{
				if (c & 0x40)
				{
					if (n > w)
					{
						n -= w;
						mp += w;
						sp += w;
						break;
					}
					else
					{
						w -= n;
						mp += n;
						sp += n;
					}
				}
				else
				{
					if (!n)
					{
						break;
					}
					if (n > w)
					{
						n -= w;
						break;
					}
					else
						w -= n;
				}
			}
		}
		w = wide;
		while ((BYTE)-1)
		{
			if (c & 0x80)
			{
				if (c & 0x40)
				{
					if (n > w)
					{
						n -= w;
						while (--w >= 0)
						{
							*dp++ = *sp++;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
						sp += n;
						break;
					}
					else
					{
						w -= n;
						while (--n >= 0)
						{
							*dp++ = *sp++;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
					}
				}
				else
				{
					b = *sp++;
					if (n > w)
					{
						while (--w >= 0)
						{
							*dp++ = b;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
						break;
					}
					else
					{
						w -= n;
						while (--n >= 0)
						{
							*dp++ = b;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
					}
				}
			}
			else
			{
				if (c & 0x40)
				{
					if (n > w)
					{
						n -= w;
						while (--w >= 0)
						{
							b = *mp++;
							*dp++ = *dp & ~b | *sp++ & b;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
						sp += n;
						mp += n;
						break;
					}
					else
					{
						w -= n;
						while (--n >= 0)
						{
							b = *mp++;
							*dp++ = *dp & ~b | *sp++ & b;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
					}
				}
				else
				{
					if (!n)
					{
						mp--;
						break;
					}
					if (n > w)
					{
						break;
					}
					else
					{
						w -= n;
						while (--n >= 0)
						{
							dp++;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
					}
				}
			}
			c = *mp++;
			n = c & 0x3f;
		}
		while ((BYTE)-1)
		{
			c = *mp++;
			if (c & 0x80)
			{
				if (c & 0x40)
					sp += c & 0x3f;
				else
					sp++;
			}
			else
			{
				if (c & 0x40)
				{
					c &= 0x3f;
					mp += c;
					sp += c;
				}
				else if (!c)
				{
					break;
				}
			}
		}
		dp = save + linewds + linewds;
	}
}
