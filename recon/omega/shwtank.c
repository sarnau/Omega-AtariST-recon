/*
 * SHWTANK.C - repaint one cybertank on the battlefield display, at 0x2174c.
 *
 * 66 bytes, one link a6,#0 frame, no locals, no tail gap, and there is no
 * test in it: it is a plain two-step forwarder, not a guarded "refresh".
 * (The brief expected a call to 0x21dee here; that jsr is at 0x21742, inside
 * the *previous* function, which ends with unlk/rts at 0x21748/0x2174a.
 * Nothing in 0x2174c..0x2178e touches 0x21dee.)
 *
 * Step one is 0x2031a, which caches four of a tank's inventory registers in
 * globals: INVGet(t, 23) -> 0x36f40, INVGet(t, 22) -> 0x36f36,
 * INVGet(t, 19) -> 0x36f38, INVGet(t, 62) -> 0x36f42.  Registers 23 and 22
 * are the tank's row and column -- tnkat() (0x20762, settled) scans exactly
 * those two, and 0x2178e feeds 0x36f40/0x36f36 to fldxy() in that order and
 * indexes fldmap[0x36f40][0x36f36] with the same y * 64 + x the committed
 * mapcell()/fldocc() use.  Register 62 is the heading: the turn routine at
 * 0x20f16 compares its argument against 0x36f42 and steps it toward that
 * value, and 0x2178e turns it into glyph 7 + dir (15 when zero), one of the
 * eight direction characters.  Register 19 becomes glyph dir - 1 (7 when
 * zero) -- the chassis/body glyph.  Hence tnkrow / tnkcol / tnkhul / tnkdir.
 *
 * Step two is 0x2178e, the painter proper: fldxy() for the pixel corner,
 * then -- only when its last argument is non-zero -- Tdraw() of the terrain
 * glyph fldmap[row][col] & 0x7f in colour 3, then, if INVGet(t, 61) >= 0,
 * either prntat() of "%02d" (0x33924) with t + 1 when option bit 128 is on
 * (0x202ac) or the two colour-4 glyphs above.  So the second argument of
 * this function is "paint the terrain under it first", which is why every
 * call site that is repainting a moved or flashing tank passes it.
 *
 * Five call sites, and they do NOT all agree on the argument count:
 *   0x864a   one argument only -- shwtank(curtank), addq #2,sp.  The flag is
 *            whatever happens to be on the stack.  K&R lets this through.
 *   0x20870  shwtank(--t, TRUE) in the square repainter, on the arm where
 *            tnkat() found a tank (t is its index + 1, hence the predecrement).
 *   0x213b0  if (0x20730(row, col)) shwtank(t, TRUE).
 *   0x214dc  inside a five-pass flash loop with 6-tick delays either side.
 *   0x21cfe  if (i != t) shwtank(curtank, TRUE).
 * The four two-argument sites all build the flag as moveb #-1,d0 / ext.w,
 * i.e. a BYTE-typed TRUE, which is what pins the parameter to BYTE here
 * (it is read as moveb 11(a6) / ext.w, and 0x2178e reads it as moveb 19(a6)).
 *
 * The masked skeleton of these 66 bytes occurs exactly once in the 0x30b90
 * text, at 0x2174c, so the match is not accidental.
 *
 * Flags: the baseline, unchanged.  No string literals.
 */
#include "portab.h"

EXTERN VOID tnkcur();			/* 0x2031a -- cache a tank's registers */
EXTERN VOID drwtank();			/* 0x2178e -- paint it on the field */

EXTERN WORD tnkrow;			/* 0x36f40 -- INVGet(t, 23) */
EXTERN WORD tnkcol;			/* 0x36f36 -- INVGet(t, 22) */
EXTERN WORD tnkhul;			/* 0x36f38 -- INVGet(t, 19) */
EXTERN WORD tnkdir;			/* 0x36f42 -- INVGet(t, 62) */

VOID shwtank(t, bg)
WORD	t;
BYTE	bg;
{
	tnkcur(t);
	drwtank(tnkrow, tnkcol, tnkhul, tnkdir, t, bg);
}
