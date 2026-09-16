/*
 * KEYGET.C - reading a key and scaling a logical point, at 0x2bcb0.
 *
 * keyget() idles until a key is waiting and folds the BIOS code into one
 * word: plain ASCII as it is, DEL as 266, the cursor keys as 258 (right),
 * 260 (down), 262 (left) and 264 (up), F1..F10 as 272..281, and the numeric
 * keypad's digits -- a digit with a scan code above 80 -- as the directions
 * 256..265 they sit on.  Any other key with no ASCII value reads 0.
 *
 * scalexy() turns a logical coordinate into pixels.  Up to 1000 is pixels;
 * 1000..3000 is cells from 2000, 3000..5000 cells from the far edge (4000),
 * 5000..7000 cells from the centre (6000); above 7000 the same three again in
 * half cells (8000, 10000, 12000).  A cell is 8 pixels, or 4 in low
 * resolution.
 */
#include "portab.h"

EXTERN LONG trap13();			/* 0x00054 -- crunts1.s: BIOS, trap #13 */
EXTERN VOID idle_tick();		/* 0x15dd0 */
EXTERN WORD scrhigh();			/* 0x2a01c */
EXTERN WORD scrwide();			/* 0x2a038 */
EXTERN WORD kbd_stat();			/* 0x2bc8c */
EXTERN WORD isdigit();			/* 0x2f408 */

EXTERN BYTE iscolor;			/* 0x392a6 */

WORD keyget()
{
	LONG k;
	WORD ch;
	WORD sc;

	while (!kbd_stat())
		idle_tick();
	k = trap13(2, 2);
	ch = k & 0xffffL;
	sc = k >> 8 >> 8;
	if (!ch)
	{
		switch (sc)
		{
		case 0x48:
			return (264);
		case 0x50:
			return (260);
		case 0x4b:
			return (262);
		case 0x4d:
			return (258);
		case 0x3b:
		case 0x3c:
		case 0x3d:
		case 0x3e:
		case 0x3f:
		case 0x40:
		case 0x41:
		case 0x42:
		case 0x43:
		case 0x44:
			return (sc - 0x3b + 272);
		default:
			;
		}
		return (0);
	}
	if (isdigit(ch) && sc > 80)
	{
		switch (ch)
		{
		case '9':
			return (257);
		case '6':
			return (258);
		case '3':
			return (259);
		case '2':
			return (260);
		case '1':
			return (261);
		case '4':
			return (262);
		case '7':
			return (263);
		case '8':
			return (264);
		case '5':
			return (256);
		case '0':
			return (265);
		}
	}
	if (ch == 127)
		return (266);
	return (ch);
}

VOID scalexy(y, x, ry, rx)
register WORD y;
register WORD x;
WORD *ry;
WORD *rx;
{
	WORD scale;

	scale = iscolor ? 4 : 8;
	if (y > 7000)
	{
		if (y > 9000)
		{
			if (y > 11000)
				*ry = (y - 12000) * (scale >> 1) + (scrhigh() >> 1);
			else
				*ry = (y - 10000) * (scale >> 1) + scrhigh();
		}
		else
			*ry = (y - 8000) * (scale >> 1);
	}
	else if (y > 5000)
		*ry = (y - 6000) * scale + (scrhigh() >> 1);
	else if (y > 3000)
		*ry = (y - 4000) * scale + scrhigh();
	else if (y > 1000)
		*ry = (y - 2000) * scale;
	else
		*ry = y;
	if (x > 7000)
	{
		if (x > 9000)
		{
			if (x > 11000)
				*rx = (x - 12000) * (scale >> 1) + (scrwide() >> 1);
			else
				*rx = (x - 10000) * (scale >> 1) + scrwide();
		}
		else
			*rx = (x - 8000) * (scale >> 1);
	}
	else if (x > 5000)
		*rx = (x - 6000) * scale + scrwide() / 2;
	else if (x > 3000)
		*rx = (x - 4000) * scale + scrwide();
	else if (x > 1000)
		*rx = (x - 2000) * scale;
	else
		*rx = x;
}
