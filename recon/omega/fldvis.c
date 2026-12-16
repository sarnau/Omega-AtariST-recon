/*
 * FLDVIS.C - is a square visible in the 9x9 tactical viewport, at 0x20730.
 *
 * optchk() (0x202ac) ands its mask against the option word at 0x39278 and
 * says whether every bit of the mask is set; bit 1 is OPT_NOGRAPH, which
 * draws the map as figures instead of graphics (options.h, and dspmode.h's
 * DV_FIGURES).  What restricts the player to the window is the other half
 * of this very expression.  inview() (0x203b4) is the four-sided
 * range test row >= vwtop() && row < vwtop() + MAPVIEW && col >= vwleft()
 * && col < vwleft() + MAPVIEW.
 *
 * The connective is && and the left operand is negated: the object tests
 * optchk's result, sets the byte with seq and branches past the inview call
 * on beq, so optchk(1) non-zero returns 0 outright and only a clear bit lets
 * inview decide.  Eight callers: 0x207e2 (fldrdw), 0x20e3a, 0x20f32,
 * 0x2100c, 0x21152 (drwstep), 0x21376, 0x2139a, 0x2147e (explode).
 */
#include "portab.h"
#include "fldvis.h"
#include "inview.h"
#include "optchk.h"

WORD fldvis(y, x)
WORD y;
WORD x;
{
	return (!optchk(OPT_NOGRAPH) && inview(y, x));
}
