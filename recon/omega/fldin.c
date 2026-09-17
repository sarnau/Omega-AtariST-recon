/*
 * FLDIN.C - is a screen point inside the 9x9 tactical viewport, at 0x20984.
 *
 * One function, 62 bytes, one link a6 frame with no locals and no tail gap.
 * The object carries no relocations at all, so every one of the 62 bytes is
 * compared literally against the image and the match is a proof, not a
 * consistency check.
 *
 * The four constants are the tactical viewport's pixel bounds.  fldxy()
 * (0x20518) builds a square's pixel corner as 8013 + (row - vwtop() + 1) * 8
 * for the y and 8008 + (col - vwleft()) * 8 for the x, so the viewport spans
 * 9 * 8 = 72 units from each base: y in [8013, 8085), x in [8008, 8080).
 * Those are exactly the numbers here, and the order of the tests fixes the
 * argument order as (y, x) -- the same row-then-column order fldxy(),
 * inview() and fldvis() use.
 *
 * One call site, 0x20d7a, inside the 858-byte routine at 0x20b44 (which runs
 * to 0x20e9e), so yes: the caller is that routine.  It is the shot-tracing
 * animation.  It opens with optchk(1), then hands the identical four
 * constants -- 8013, 8008, 8085, 8080 -- to 0x2c2ba, the routine that scales
 * a logical rectangle into the clip globals; reads attributes 23 and 22 of
 * the firing tank; turns it toward the target with 0x20f16 or fails with
 * Error(0x338e0); takes both pixel corners from fldxy(); nudges them to the
 * square centres with subq/addq #4 and the delta tables at 0x3386c/0x3385c;
 * and then walks the line in max(abs(dy), abs(dx)) steps.  At each step it
 * interpolates the point, asks this function whether the point is still on
 * the field, and only then does setshow(0), the draw at 0x209c2, scrflip()
 * and the timrd() pacing.  So this is the per-step visibility gate for the
 * tracer: the clip rectangle stops the pixels leaving the viewport, and this
 * stops the work being done at all once the shot has left it.
 *
 * No string literals are referenced, and the function calls nothing.
 *
 * Name: no committed module names 0x20984 and no string attests it, so fldin
 * is coined -- "is this field point in?", the pixel-space twin of fldvis()
 * (0x20730), which answers the same question for a square.  namecheck is
 * clean and nothing in recon/omega uses the name or the address.
 *
 * Flags: the round baseline, nothing added.  The && chain compiles to the
 * sge/slt/tst ladder and the closing and.w #1 on c168 -v alone, exactly as
 * committed isdigit() in isalpha.c does.
 */
#include "portab.h"
#include "coords.h"
#include "fldin.h"

WORD fldin(sy, sx)
WORD	sy;			/* viewport pixel y */
WORD	sx;			/* viewport pixel x */
{
	return (sy >= AT(13) && sy < AT(85) && sx >= AT(8) && sx < AT(80));
}
