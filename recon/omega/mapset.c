/*
 * MAPSET.C - move the tactical map's viewport to a battlefield square, at
 * 0x21d16.
 *
 * One function, 40 bytes, one link a6 frame and no tail gap.  It ends at
 * 0x21d3c/rts and 0x21d12/0x21d14 is the previous function's unlk/rts, so
 * the boundaries are exact.
 *
 * Two WORD arguments.  All eight callers agree: each pushes exactly two
 * words and then addq #4,sp, and six of the eight push the same expression
 * pair -- the current square's column byte at 0x39142 minus one, then its
 * row byte at 0x390e2 minus one, column last so column is the first
 * argument.  0x39142/0x390e2 are the pair cybertank register 22 / register
 * 23 are read into (0x8262 and 0x2120a take INVGet(curtank, 22), 0x21c76
 * and 0x21c96 write both back), and drwstrt.c already names 0x39033 strty
 * and 0x39035 strtx -- 0x17da4 and 0x181d4 load strtx[team] into 0x39142.
 * So the arguments are (column, row) and they are zero-based where
 * 0x39142/0x390e2 are one-based.
 *
 * The four destinations are two pairs, and the second of each pair is the
 * live variable:
 *   0x38f1a, 0x390d4  the viewport's column and row.  The map-edit paint at
 *                     0x2704 gates on them -- 0x276c..0x2788 accept a
 *                     column in [0x38f1a-3, 0x38f1a+6) and 0x2748..0x2764 a
 *                     row in [0x390d4-3, 0x390d4+6), which is exactly the
 *                     nine-square window inview() tests through the corner
 *                     helpers at 0x20490 (max(0x39142-4, -3)) and 0x204b0
 *                     (max(0x390e2-4, -3)); and 0x3526/0x3530 save them off
 *                     beside the byte pair.  0xdbe and 0xd80 hand their
 *                     addresses to a dialog as editable fields.
 *   0x38f16, 0x39efc  write-only shadows.  A scan of the whole text for the
 *                     longs 0x00038f16 and 0x00039efc finds four sites each
 *                     and every one is a destination: here, 0xf18/0xf22 and
 *                     0x36be/0x36c8 (both "shadow = live", inside the
 *                     TEREDIT screen), and 0x1ae0 ("omapy = omapx = 0").
 *                     Nothing ever reads them.  They shadow the live pair
 *                     the way 0x364b8/0x36498 shadow 0x364a0/0x364a2 in the
 *                     same editor -- also write-only -- so this is one
 *                     abandoned idiom, not two.
 *
 * The eight callers, and what they want:
 *   0xc54    TEREDIT start-up: mapset(0, 0), then the parallel pair is
 *            zeroed inline at 0xc5c.
 *   0x181a   and 0x21dde, after clearing the field at 0x2041a and setting
 *            0x39142 = 0x390e2 = 1: mapset(0, 0).  0x21dde is four bytes
 *            before the full map redraw at 0x21dee, so the viewport is
 *            placed and then the map is painted.
 *   0x8280   and 0x21228, after reloading the followed tank's column from
 *            INVGet(curtank, 22).
 *   0x17dc4  and 0x1820c, after taking the team's start square from
 *            strtx[]/strty[].
 *   0x2135e  inside the mover, on the arm where the tank that moved is
 *            curtank.
 *
 * Both assignments are chained, not two statements: the argument is loaded
 * into d0 once and stored twice, and the shadow is stored first, which is
 * the right-hand assignment of "mapx = omapx = x".  Two statements would
 * reload the parameter.
 *
 * No string literals are referenced; no local frame.
 *
 * Flags: the baseline, unchanged.
 */
#include "portab.h"

EXTERN WORD mapx;			/* 0x38f1a -- viewport column, 0-based */
EXTERN WORD mapy;			/* 0x390d4 -- viewport row, 0-based */
EXTERN WORD omapx;			/* 0x38f16 -- write-only shadow of mapx */
EXTERN WORD omapy;			/* 0x39efc -- write-only shadow of mapy */

VOID mapset(x, y)
WORD	x;
WORD	y;
{
	mapx = omapx = x;
	mapy = omapy = y;
}
