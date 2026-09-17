/*
 * KEYGET.C - reading a key and scaling a logical point, at 0x2bcb0.
 *
 * keyget() idles until a key is waiting and folds the BIOS code into one
 * word: plain ASCII as it is, DEL as K_DELETE, the cursor keys as K_RIGHT,
 * K_DOWN, K_LEFT and K_UP, F1..F10 as K_F(1)..K_F(10), and the numeric
 * keypad's digits -- a digit with a scan code above SC_DOWN's -- as the
 * directions they sit on, K_KP5..K_KP0 (keyget.h).  Any other key with no
 * ASCII value reads 0.
 *
 * scalexy() turns a logical coordinate into pixels.  Up to 1000 is pixels;
 * 1000..3000 is cells from 2000, 3000..5000 cells from the far edge (4000),
 * 5000..7000 cells from the centre (6000); above 7000 the same three again in
 * half cells (8000, 10000, 12000).  A cell is 8 pixels, or 4 in low
 * resolution.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "ctype.h"
#include "kbd.h"
#include "keyget.h"
#include "osbind.h"
#include "scrsize.h"
#include "scrwide.h"
#include "sndidle.h"
#include "tosdefs.h"

/*
 * The scan codes keyget() looks at.  A digit whose scan code is above
 * SC_DOWN's comes from the numeric keypad.
 */
#define SC_F1		0x3b		/* F1..F10 are 0x3b..0x44 */
#define SC_F2		0x3c
#define SC_F3		0x3d
#define SC_F4		0x3e
#define SC_F5		0x3f
#define SC_F6		0x40
#define SC_F7		0x41
#define SC_F8		0x42
#define SC_F9		0x43
#define SC_F10		0x44
#define SC_UP		0x48
#define SC_LEFT		0x4b
#define SC_RIGHT	0x4d
#define SC_DOWN		0x50
#define ASCII_DEL	127

WORD keyget()
{
	LONG k;
	WORD ch;
	WORD sc;

	while (!kbd_stat())
		idle_tick();
	k = Bconin(CON);
	ch = k & 0xffffL;
	sc = k >> 8 >> 8;
	if (!ch)
	{
		switch (sc)
		{
		case SC_UP:
			return (K_UP);
		case SC_DOWN:
			return (K_DOWN);
		case SC_LEFT:
			return (K_LEFT);
		case SC_RIGHT:
			return (K_RIGHT);
		case SC_F1:
		case SC_F2:
		case SC_F3:
		case SC_F4:
		case SC_F5:
		case SC_F6:
		case SC_F7:
		case SC_F8:
		case SC_F9:
		case SC_F10:
			return (sc - SC_F1 + K_F1);
		default:
			;
		}
		return (0);
	}
	if (isdigit(ch) && sc > SC_DOWN)
	{
		switch (ch)
		{
		case '9':
			return (K_KP9);
		case '6':
			return (K_RIGHT);
		case '3':
			return (K_KP3);
		case '2':
			return (K_DOWN);
		case '1':
			return (K_KP1);
		case '4':
			return (K_LEFT);
		case '7':
			return (K_KP7);
		case '8':
			return (K_UP);
		case '5':
			return (K_KP5);
		case '0':
			return (K_KP0);
		}
	}
	if (ch == ASCII_DEL)
		return (K_DELETE);
	return (ch);
}

VOID scalexy(y, x, ry, rx)
register WORD y;
register WORD x;
WORD *ry;
WORD *rx;
{
	WORD scale;

	scale = iscolor ? CELLPX_LOW : CELLPX;
	if (y > CO_HALF - CO_SPAN)
	{
		if (y > CO_HALFFAR - CO_SPAN)
		{
			if (y > CO_HALFMID - CO_SPAN)
				*ry = (y - CO_HALFMID) * (scale >> 1)
				    + (scrhigh() >> 1);
			else
				*ry = (y - CO_HALFFAR) * (scale >> 1)
				    + scrhigh();
		}
		else
			*ry = (y - CO_HALF) * (scale >> 1);
	}
	else if (y > CO_CELLMID - CO_SPAN)
		*ry = (y - CO_CELLMID) * scale + (scrhigh() >> 1);
	else if (y > CO_CELLFAR - CO_SPAN)
		*ry = (y - CO_CELLFAR) * scale + scrhigh();
	else if (y > CO_CELL - CO_SPAN)
		*ry = (y - CO_CELL) * scale;
	else
		*ry = y;
	if (x > CO_HALF - CO_SPAN)
	{
		if (x > CO_HALFFAR - CO_SPAN)
		{
			if (x > CO_HALFMID - CO_SPAN)
				*rx = (x - CO_HALFMID) * (scale >> 1)
				    + (scrwide() >> 1);
			else
				*rx = (x - CO_HALFFAR) * (scale >> 1)
				    + scrwide();
		}
		else
			*rx = (x - CO_HALF) * (scale >> 1);
	}
	else if (x > CO_CELLMID - CO_SPAN)
		*rx = (x - CO_CELLMID) * scale + scrwide() / 2;
	else if (x > CO_CELLFAR - CO_SPAN)
		*rx = (x - CO_CELLFAR) * scale + scrwide();
	else if (x > CO_CELL - CO_SPAN)
		*rx = (x - CO_CELL) * scale;
	else
		*rx = x;
}
