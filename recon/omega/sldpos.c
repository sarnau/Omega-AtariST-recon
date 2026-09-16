#include "portab.h"
#include "coords.h"
#include "keyget.h"
#include "scalrel.h"
#include "sldpos.h"
#include "slider.h"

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
		scalrel(lo, x, 0, HALVES(sb->sl_len), &y, &hi);
		lo = x;
	} else
		scalrel(lo, x, HALVES(sb->sl_len), 0, &hi, &y);
	if (sb->sl_max > 1) {
		n = hi - lo;
		n = n * (LONG)val;
		n = n / (LONG)(sb->sl_max - 1);
		n += lo;
		return (n);
	}
	return (lo);
}
