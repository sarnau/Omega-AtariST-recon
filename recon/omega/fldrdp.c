/*
 * FLDRDP.C - repaint the battlefield squares under an 8x8 glyph, at 0x20ac2.
 *
 * One function, 130 bytes, one link a6 frame (#0 -- no locals) and no tail
 * gap.  No string literals are referenced.
 *
 * There is exactly one call site, 0x20e04, inside the 858-byte shot
 * animation at 0x20b44 -- the routine that carries "Bad Shot from
 * %d,%d to %d,%d" at 0x338e0 and is being reconstructed in parallel this
 * round.  So this is one of its helpers and the caller fixes the whole
 * signature; nothing else in the image references it.
 *
 * That caller interpolates the shot along the line from the firing tank to
 * the target: fldxy() (0x20518) gives the pixel corners of both squares, it
 * pulls them to the square centres (-4 in y, +4 in x, the square being
 * y-8..y by x..x+8), adds the per-facing muzzle offsets out of 0x3386c and
 * 0x3385c, and walks (y, x) in max(|dy|,|dx|)/2 steps.  At each step it
 * draws the shot glyph with 0x209c2, which ends in Tdraw(y + 4, (x & ~3) -
 * 4, ...), delays, and then calls here with (y + 4, x - 4) -- the same
 * corner, so the argument is the top-left corner of the glyph cell in the
 * viewport's pixel coordinates, not a square.  (0x209c2 snaps its x to a
 * multiple of four and this does not; the two can differ by up to three
 * pixels, which never leaves the block of four squares below.)
 *
 * The unnamed routine at 0x204d0 is the exact inverse of fldxy: it takes a
 * viewport pixel (y, x) and writes the square through two pointers, row =
 * currow - 4 + (y - 8013) / 8 and col = curcol - 4 + (x - 8008) / 8.  No
 * committed module names it, so fldrc is mine and should give way if that
 * routine is reconstructed under another name.  Here it is handed the
 * addresses of the parameters themselves, so y and x are converted in
 * place and hold the square from then on -- that is why the frame has no
 * locals at all.
 *
 * The four repaints are the four squares an 8x8 cell at that corner can
 * overlap.  fldxy puts square r at y = 8013 + (r - vwtop() + 1) * 8 with
 * vwtop() = max(currow - 4, -3), so on the unclamped path fldrc's row comes
 * back one greater than the square whose corner it was given, while the
 * column comes back exactly.  Undoing that, the cell spans rows y-1 and y
 * and columns x and x+1, which is the order the object emits them in:
 * (y-1, x), (y, x), (y-1, x+1), (y, x+1).  Mode 2 is the same "as it
 * stands" repaint drwstep uses after its arrow.
 *
 * Flags: the round's baseline, unchanged.  Every one of the 130 bytes is
 * accounted for -- resolving _fldrc and _fldrdw from the object's own
 * symbol table and relocation stream and patching them in gives a byte-for-
 * byte match against the image, with nothing left masked.
 */
#include "portab.h"

EXTERN VOID fldrc();			/* 0x204d0 -- viewport pixel -> square */
EXTERN VOID fldrdw();			/* 0x207d2 -- repaint one square as it stands */

VOID fldrdp(y, x)
WORD	y;
WORD	x;
{
	fldrc(y, x, &y, &x);
	fldrdw(y - 1, x, 2);
	fldrdw(y, x, 2);
	fldrdw(y - 1, x + 1, 2);
	fldrdw(y, x + 1, 2);
}
