/*
 * FLDRC.C - tactical viewport pixel point back to a battlefield square, at
 * 0x204d0.
 *
 * One function, 72 bytes, one link a6 frame with no locals and no tail gap,
 * sitting immediately below fldxy (0x20518) whose inverse it is.  Committed
 * fldrdp.c (0x20ac2) declares it and calls it as fldrc(y, x, &y, &x),
 * converting its own parameters in place -- which is why the frame is empty.
 * Three call sites: 0x20ad6 in fldrdp, plus 0x2726 and 0x30ea, and both of
 * those push (y, x, &row, &col) and clean twelve bytes, so the last two
 * parameters are WORD pointers and row is declared before col.
 *
 * Two details are worth recording because they are not what the neighbours
 * would lead you to expect.
 *
 * The statements are in plain source order, row first.  fldxy writes its
 * column statement first, opposite to its own parameter order; that
 * inversion is local to fldxy and is not a house convention -- this
 * function, its exact inverse, does not share it.  Writing the column first
 * here does not match.
 *
 * The division is a real division and not a shift: both halves are
 * ext.l/divs.w #8, where >> 3 would have given asr.w.  The coordinate is
 * signed and genuinely goes negative -- the viewport origin is max(n-4,-3)
 * -- so the round-toward-zero of / is load-bearing.
 *
 * Note it reads currow and curcol directly and subtracts 4, without the
 * max(n-4,-3) clamp that vwtop (0x204b0) and vwleft (0x20490) apply.  So it
 * inverts fldxy only on the unclamped path, exactly as fldrdp.c states.
 *
 * Flags: the baseline, unchanged.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "fldrc.h"

VOID fldrc(y, x, prow, pcol)
WORD y;
WORD x;
WORD *prow;
WORD *pcol;
{
	*prow = currow - MAPVIEW / 2 + (y - AT(13)) / 8;
	*pcol = curcol - MAPVIEW / 2 + (x - AT(8)) / 8;
}
