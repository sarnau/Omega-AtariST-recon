/*
 * SETPAL.C - the screen palette, at 0x29f42.
 *
 * setpal() takes the 64-byte colour block a picture file carries -- sixteen
 * four-byte entries, an unused byte and then one byte each of red, green and
 * blue on a 0..255 scale -- and folds it into the sixteen words Setpalette
 * wants, three bits a gun.  36 is 255/7 rounded up, so 255 divides down to 7
 * and 0 to 0.  The caller at 0x29ff6 waits for a vertical blank first; the
 * one at 0x17b00 does not.
 *
 * Flags: the baseline plus -Y for the byte mask on the char load -- move.b
 * straight into and.w #255, no ext.w between them -- and -U, because the
 * three addresses this works out are arithmetic and go through a data
 * register.  as68 -n: both branches of the loop are word-sized here.
 */
#include "portab.h"

EXTERN LONG trap14();			/* 0x00064 -- crunts1.s: XBIOS, trap #14 */

EXTERN WORD stpal[];			/* 0x36ff2 -- scrinit.c: the sixteen hardware words */

VOID setpal(p)
BYTE *p;
{
	WORD i;

	for (i = 0; i < 16; i++) {
		p++;
		stpal[i] = ((*p++ & 0xff) / 36) << 8;
		stpal[i] += ((*p++ & 0xff) / 36) << 4;
		stpal[i] += (*p++ & 0xff) / 36;
	}
	trap14(6, stpal);
}
