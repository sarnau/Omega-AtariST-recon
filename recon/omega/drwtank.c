/*
 * DRWTANK.C - draw one cybertank on the battle screen's character map, at
 * 0x2178e.
 *
 * One function, 264 bytes, one link a6 frame and no tail gap.  This is the
 * character display the terrain lives on, not the little colour-block map:
 * it goes through fldxy() (0x20518), which turns a battlefield square into
 * the logical corner Tdraw() (0x17208) takes, exactly as drwstrt() does for
 * the two start markers.  drwblip()/mapcell() paint the same battlefield
 * with fillrec() instead and are a different surface.
 *
 * The arguments are pinned by three of the four call sites.  0x2174c is the
 * wrapper immediately above: it calls 0x2031a, which loads a tank's four
 * registers into the globals at 0x36f40 (register 23, the row), 0x36f36
 * (register 22, the column), 0x36f38 (register 19) and 0x36f42 (register
 * 62), and then hands them here in that order, followed by the tank's own
 * index and a BYTE flag.  0x218a0, the all-tanks loop inside 0x21896, does
 * the same for every tank that inview() accepts, with the flag zero.  So
 * the first two arguments are the square, in row-then-column order -- the
 * order fldxy() and fldmap[][] both use -- and the fifth is the tank.
 *
 * Registers 19 and 62 are headings: 0x20e9e steps one of them toward
 * another and clamps the result into 0..7 at both ends, and the two glyphs
 * drawn here are (h - 1) mod 8 and that plus 8, written out as the
 * conditional the object has.  Two overlaid characters in colour 4, so the
 * font's 0..7 and 8..15 are two sets of eight directions -- hull and
 * turret.  The terrain glyph they cover is the low seven bits of the
 * battlefield cell itself, drawn in colour 3; bit 7 of that cell is the
 * "a tank stands here" flag mapcell() and fldocc() split on, so it has to
 * be masked off before the byte is used as a character.
 *
 * 0x202ac is the option-word query: it ands the mask against the word at
 * 0x39278 and says whether every bit of it is set (0x202f4 is the setter,
 * 0x202ca and 0x20730 two more readers).  With bit 128 on the tactical
 * display labels each tank with its number rather than drawing the
 * direction pair, which is where the "%02d" at 0x33924 goes -- the only
 * bare "%02d" in the image, and this is its only reference.  prntat()
 * (0x15ba8) takes the row first like Tdraw(), so the label sits six units
 * above the square's corner and square with it; the colour is -1.
 *
 * Register 61 is the property drwblip() and mapblnk() sort the tanks by.
 * INVGet() returns it sign-extended from a byte, and a negative one means
 * there is nothing to draw at all -- the terrain has already been put back
 * by then, which is what the flag is for: the two callers that are moving a
 * tank pass it true so the square it is leaving is repainted first, and the
 * whole-screen redraw passes false because the terrain is already there.
 *
 * Flags: the baseline, plus -Q, -@idx2d and -@addk.  -@idx2d is mapcell's
 * flag, extended to the load side of the same rule -- see the report.
 * -@addk is new: an add of a constant is emitted as written, so x + 0 keeps
 * its add and y + -6 does not become a subtraction.
 */
#include "portab.h"

EXTERN VOID fldxy();			/* 0x20518 -- square to logical corner */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN WORD INVGet();			/* 0x2cdde */
EXTERN WORD optchk();			/* 0x202ac -- are all these option bits set */
EXTERN VOID prntat();			/* 0x15ba8 -- printf at a logical position */

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

VOID drwtank(row, col, face, turn, t, erase)
WORD	row;
WORD	col;
WORD	face;
WORD	turn;
WORD	t;
BYTE	erase;
{
	WORD	y;
	WORD	x;

	fldxy(row, col, &y, &x);
	if (erase)
		Tdraw(y, x, 3, fldmap[row][col] & 0x7f);
	if (INVGet(t, 61) < 0)
		return;
	if (optchk(128))
		prntat(y + -6, x + 0, -1, "%02d", t + 1);
	else {
		Tdraw(y, x, 4, face ? face - 1 : 7);
		Tdraw(y, x, 4, turn ? 7 + turn : 15);
	}
}
