/*
 * ONMAP.C - is (row, col) a square of the 64x64 battlefield, at 0x2037a.
 *
 * One function, 58 bytes, one link a6 frame with no locals and no tail gap.
 * The object carries no relocations at all, so all 58 bytes are compared
 * literally against the image; the same 58-byte pattern occurs exactly once
 * in the whole text segment, so the match is a proof, not a mask-consistent
 * guess.
 *
 * Nothing but the plain array-bounds test on the map: "row >= 0 &&
 * row < 64 && col >= 0 && col < 64", compiled to the sge/slt/tst.b ladder
 * and the closing and.w #1 that c168 -v emits for a && chain used as a
 * value -- the same shape committed isdigit() (isalpha.c) and fldin()
 * (0x20984) have.  The two ">= 0" operands compare a word in the frame
 * against zero, so they are tst.w fp@(n) rather than a cmpi.w, which is why
 * this is 58 bytes where fldin(), with four non-zero bounds, is 62.
 *
 * This is the map-space test, not the viewport test.  Its neighbour
 * inview() (0x203b4) has the identical four-operand shape but compares
 * against vwtop()/vwleft(), and fldin() (0x20984) answers the same question
 * in viewport pixels.  Committed fldset.c states this body outright.
 *
 * Three call sites, all in committed modules: drwfld 0x20636, fldrdw
 * 0x20816, fldset 0x208de.  Each pushes fp@(10) then fp@(8), i.e. calls it
 * (row, col) -- the row-then-column order fldxy(), fldvis() and fldset()
 * all use.  All three test the result with a plain beq, so the two-valued
 * 0/1 return is never relied on for more than truth, but the and.w #1 in
 * the image says the source really did write the && chain as the returned
 * expression rather than as an if/else.
 *
 * The name is settled by the committed modules: fldset.c, drwfld.c and
 * fldrdw.c all declare "EXTERN WORD onmap();" against 0x2037a.  Nothing
 * else in recon/omega uses the identifier or gives this address a second
 * name.
 *
 * No string literals are referenced, and the function calls nothing.  Every
 * branch in it is a backward-free short beq that the toolchain reproduces
 * exactly, so none of the open forward-branch-width question applies here.
 *
 * Flags: the round baseline, nothing added.
 */
#include "portab.h"
#include "commons.h"
#include "onmap.h"

WORD onmap(row, col)
WORD	row;			/* map row, 0..63 */
WORD	col;			/* map column, 0..63 */
{
	return (row >= 0 && row < MAPSIZE && col >= 0 && col < MAPSIZE);
}
