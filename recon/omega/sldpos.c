#include "portab.h"

typedef struct {
	WORD	sl_pad0;
	WORD	sl_pad2;
	WORD	(*sl_func)();
	WORD	*sl_val;
	WORD	sl_pad12;
	WORD	sl_pad14;
	WORD	sl_y;
	WORD	sl_x;
	WORD	sl_pad20;
	WORD	sl_len;
	WORD	sl_max;
	WORD	sl_pad26;
	BYTE	sl_flags;
	BYTE	sl_pad29;
	WORD	sl_pad30;
} SLIDE;

EXTERN VOID scalexy();			/* 0x2be24 */
EXTERN VOID scalrel();			/* 0x2c0ba -- scalrel.c */

WORD sldpos(sb, val)
SLIDE *sb;
WORD val;
{
	LONG n;
	WORD lo;
	WORD x;
	WORD hi;
	WORD y;

	scalexy(sb->sl_y, sb->sl_x, &lo, &x);
	if (sb->sl_flags & 0x40) {
		scalrel(lo, x, 0, 4000 + sb->sl_len, &y, &hi);
		lo = x;
	} else
		scalrel(lo, x, 4000 + sb->sl_len, 0, &hi, &y);
	if (sb->sl_max > 1) {
		n = hi - lo;
		n = n * (LONG)val;
		n = n / (LONG)(sb->sl_max - 1);
		n += lo;
		return (n);
	}
	return (lo);
}
