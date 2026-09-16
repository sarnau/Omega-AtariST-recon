/*
 * MOUPLOT.C - drawing the mouse cursor into the screen and lifting it off
 * again, at 0x2b0c6.
 *
 * mouplot() draws the cursor with its hotspot at (y, x): the and-mask and the
 * xor-image of the installed shape (gmouse) are shifted to the pixel column,
 * clipped at the screen's left and right edges and at its bottom, and the
 * words underneath are saved to gmimage before they are overwritten.  Rows
 * cut off at the top skip the same number of words of both tables.  In low
 * resolution the first plane takes mask and image, the other three the mask
 * alone.  gmsvofs is the saved word offset of the cursor's top left word and
 * gmsvcnt the number of rows saved.  front selects scrdraw when scrback()
 * says the drawing page is the one showing, scralt otherwise.
 *
 * moudsp() copies a saved block back -- gmimage to lift the cursor, or a
 * caller's buffer (mourimg) -- two words per row in monochrome, eight in low
 * resolution.  mourest() drops the cursor nesting count and lifts the cursor
 * when it reaches zero; the count never goes below -1.
 *
 * gmouse is the 516-byte cursor definition moudef() copies in: two hotspot
 * bytes and a pad word, then 128 words of mask from [4] and 128 of image
 * from [260] -- the two leas at 0x2b1e4 and 0x2b1ee.
 */
#include "portab.h"

EXTERN BYTE scrback();			/* 0x29f0c -- the drawing page is the shown one */
EXTERN WORD scrhigh();			/* 0x2a01c */
EXTERN WORD scrwide();			/* 0x2a038 */

EXTERN WORD gmsavey;			/* 0x37012 -- screen y the cursor was drawn at */
EXTERN BYTE gmimage[];			/* 0x3702c -- the words under the cursor */
EXTERN WORD gmsvcnt;			/* 0x37130 -- rows saved in gmimage */
EXTERN BYTE gmouse[];			/* 0x37134 -- the installed cursor */
EXTERN WORD gmdrawn;			/* 0x3733a -- cursor-on-screen nesting count */
EXTERN WORD gmsavex;			/* 0x37358 -- screen x the cursor was drawn at */
EXTERN UWORD gmsvofs;			/* 0x37368 -- word offset of the saved block */
EXTERN BYTE ismono;				/* 0x38f8a */
EXTERN LONG scrdraw;			/* 0x39270 */
EXTERN BYTE iscolor;			/* 0x392a6 */
EXTERN LONG scralt;				/* 0x3afd4 */

VOID moudsp(front, src)
BYTE front;
register LONG *src;
{
	LONG base;
	register LONG *dp;
	register WORD n;

	if (scrback())
		base = front ? scrdraw : scralt;
	else
		base = front ? scralt : scrdraw;
	dp = (LONG *) (base + (gmsvofs << 1));
	n = gmsvcnt;
	if (ismono)
	{
		while (--n >= 0)
		{
			*dp = *src++;
			dp += 20;
		}
	}
	else if (iscolor)
	{
		while (--n >= 0)
		{
			*dp++ = *src++;
			*dp++ = *src++;
			*dp++ = *src++;
			*dp++ = *src++;
			dp += 36;
		}
	}
}

VOID mourest()
{
	if (--gmdrawn != 0)
	{
		if (gmdrawn < -1)
			gmdrawn = -1;
	}
	else
	{
		moudsp((BYTE) -1, gmimage);
		gmsvcnt = 0;
	}
}

VOID mouplot(y, x, front)
WORD y;
WORD x;
BYTE front;
{
	WORD *img;
	WORD *msk;
	WORD lmask;
	WORD rmask;
	WORD t;
	WORD sh;
	WORD rsh;
	WORD rows;
	register UWORD w;
	register WORD m1;
	register WORD i1;
	register WORD m2;
	register WORD *sv;
	register WORD *save;

	gmsavey = y = y - gmouse[0];
	gmsavex = x = x - gmouse[1];
	img = (WORD *) &gmouse[260];
	msk = (WORD *) &gmouse[4];
	save = (WORD *) gmimage;
	rows = scrhigh();
	if (y > rows - 16)
		rows = rows - y;
	else if (y < 0)
	{
		rows = 16 + y;
		img += -y;
		msk += -y;
		y = 0;
	}
	else
		rows = 16;
	gmsvcnt = rows;
	sh = x & 15;
	rsh = 16 - sh;
	if (x >= scrwide() - 16)
		rmask = 0;
	else
		rmask = -1;
	if (x < 0)
		lmask = 0;
	else
		lmask = -1;
	if (scrback())
		sv = front ? scrdraw : scralt;
	else
		sv = front ? scralt : scrdraw;
	if (ismono)
	{
		gmsvofs = y * 40 + (x >> 4);
		sv += gmsvofs;
		while (rows-- > 0)
		{
			w = *msk++;
			m1 = w >> sh & lmask;
			m1 ^= -1;
			m2 = w << rsh & rmask;
			m2 ^= -1;
			w = *img++;
			i1 = w >> sh & lmask;
			t = w << rsh & rmask;
			*save++ = w = *sv;
			*sv++ = w & m1 ^ i1;
			*save++ = w = *sv;
			*sv++ = w & m2 ^ t;
			sv += 38;
		}
	}
	else if (iscolor)
	{
		gmsvofs = y * 80 + (x >> 2 & -4);
		sv += gmsvofs;
		while (rows-- > 0)
		{
			w = *msk++;
			m1 = w >> sh & lmask;
			m1 ^= -1;
			m2 = w << rsh & rmask;
			m2 ^= -1;
			w = *img++;
			i1 = w >> sh & lmask;
			t = w << rsh & rmask;
			*save++ = w = *sv;
			*sv++ = w & m1 ^ i1;
			*save++ = w = *sv;
			*sv++ = w & m1;
			*save++ = w = *sv;
			*sv++ = w & m1;
			*save++ = w = *sv;
			*sv++ = w & m1;
			*save++ = w = *sv;
			*sv++ = w & m2 ^ t;
			*save++ = w = *sv;
			*sv++ = w & m2;
			*save++ = w = *sv;
			*sv++ = w & m2;
			*save++ = w = *sv;
			*sv++ = w & m2;
			sv += 72;
		}
	}
}
