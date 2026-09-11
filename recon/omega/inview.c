/*
 * INVIEW.C - is a square inside the 9x9 tactical viewport, at 0x203b4.
 *
 * One function, 102 bytes, one link a6 frame and no tail gap.  The name is
 * fixed by committed drwstrt.c, drwtnks.c, fldvis.c and tnkfire.c, which all
 * declare EXTERN WORD inview() at this address; the argument order, row
 * first, comes from drwtnks.c's inview(tnkrow, tnkcol).  Five call sites:
 * 0x20750 (fldvis), 0x20c8c, 0x20c9e, 0x218b8, 0x22250.
 *
 * The body is the four-sided range test committed fldvis.c describes,
 * row >= vwtop() && row < vwtop() + 9 && col >= vwleft() &&
 * col < vwleft() + 9, and the object confirms the connective: every one of
 * the four operands ends in the same sge/slt, tst.b d0, beq-to-the-end
 * chain and the value falls out of and.w #1,d0, exactly the shape onmap()
 * (0x2037a) has for its own four-way &&.
 *
 * vwtop() (0x204b0) and vwleft() (0x20490) are called ONCE each, not once
 * per operand: link a6,#-4 gives two words, vwtop's result is kept at -2 and
 * vwleft's at -4, and the two `+ 9' halves reload the local into d1 and
 * add.w #9 rather than calling again.  So the source caches them in locals
 * the way committed drwfld.c does with trow/lcol, and the declaration order
 * is the call order -- the top row is the first local.
 *
 * No -@notcc here.  fldvis needed it for the `!' of a non-relational; this
 * function has no `!', and the stock flag set reproduces all 102 bytes.
 */
#include "portab.h"

EXTERN WORD vwtop();			/* 0x204b0 -- viewport's top row */
EXTERN WORD vwleft();			/* 0x20490 -- viewport's left column */

WORD inview(row, col)
WORD row;
WORD col;
{
	WORD trow;
	WORD lcol;

	trow = vwtop();
	lcol = vwleft();
	return (row >= trow && row < trow + 9 && col >= lcol && col < lcol + 9);
}
