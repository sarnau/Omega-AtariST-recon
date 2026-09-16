/*
 * SLDSET.C - clamp a scroll bar's value and repaint the thumb, at 0x27762.
 *
 * One function, called by sldhit() just above it after the bar's callback has
 * stepped the value.  The callback is free to run off either end, so the
 * value is pulled back into [0, sl_max) here and written back through
 * sl_val before anything is drawn.  Both clamps are chained assignments --
 * the bar's word and the local both take the new value out of the same
 * register -- which is why the zero arm is move #0 and not clr.
 *
 * old is what the value was before the step.  If it survived the clamp
 * unchanged there is nothing to redraw and the function returns; the return
 * is braced, so the test is a skip-branch over a bra to the epilogue rather
 * than the single inverted branch an unbraced one gives.
 *
 * Otherwise slddraw() is handed the old thumb pixel and the new one, so it
 * can erase one and paint the other.  old < 0 means "no old thumb" -- the
 * caller's first paint -- and passes -1 instead of a pixel.  Arguments push
 * right to left, so the new position is computed first.
 *
 * Flags: the baseline plus -J, so the sl_max compare renders against the
 * (An) operand in place instead of loading it into a scratch register first,
 * and -Q, so the ?: builds its answer in d0 and is pushed once after the
 * join rather than pushed separately in each arm.  -N is inert here.
 */
#include "portab.h"

/*
 * The scroll bar, as in sldhit.c: only the fields this module touches are
 * named, the rest is padding of the right width, 32 bytes in all.
 */
typedef struct {
	WORD	sl_pad0;
	WORD	sl_pad2;
	WORD	(*sl_func)();
	WORD	*sl_val;			/* the value the bar shows */
	WORD	sl_pad12;
	WORD	sl_pad14;
	WORD	sl_y;
	WORD	sl_x;
	WORD	sl_pad20;
	WORD	sl_len;
	WORD	sl_max;				/* one past the largest legal value */
	WORD	sl_pad26;
	BYTE	sl_flags;
	BYTE	sl_pad29;
	WORD	sl_pad30;
} SLIDE;

EXTERN WORD sldpos();			/* 0x27444 -- thumb pixel for a value */
EXTERN VOID slddraw();			/* 0x27546 -- erase the thumb at one pixel, paint another */

VOID sldset(sb, old)
SLIDE *sb;
WORD old;
{
	WORD v;

	v = *sb->sl_val;
	if (v >= sb->sl_max)
		*sb->sl_val = v = sb->sl_max - 1;
	if (v < 0)
		*sb->sl_val = v = 0;
	if (v == old) {
		return;
	}
	slddraw(sb, (old >= 0) ? sldpos(sb, old) : -1, sldpos(sb, v));
}
