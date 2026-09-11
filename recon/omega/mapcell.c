/*
 * MAPCELL.C - repaint one square of the battle screen's tactical map, at
 * 0x22126.
 *
 * One function, 190 bytes, one link a6 frame and no tail gap.  The screen is
 * the battle display (the module that carries "Bad Shot from %d,%d to %d,%d"
 * at 0x338e0 and the "OSICOM I Orbital / Satellite Relay" banner at 0x3392a).
 * Its map is a byte grid 64 columns wide at 0x39f0e, one byte per square:
 * bit 7 says a cybertank is standing there and bits 0..6 are the terrain
 * code, which indexes the 128-entry colour table at 0x337f6 -- the table sits
 * immediately after the ",-./01234FG" literal at 0x337ea, so it is this
 * screen's own data.  One square is one logical unit, and the grid's origin
 * is (8021, 8012) in the coordinate space fillrec() takes.
 *
 * Three callers, and between them they pin the argument order and the
 * meaning of the two halves of the cell byte:
 *   0x20802  a move that was refused: the square is repainted as it stands.
 *   0x21306  and 0x21316, the two arms of one decision inside the mover at
 *            0x2124a.  That routine has already written the tank's new
 *            square (or _i #128 at 0x212ce) and cleared its old one
 *            (andi #127 at 0x212ec); when the map is showing it repaints the
 *            old square first and then the new one, so the pair fixes
 *            mapcell(row, column) -- 0x212fe/0x21302 push the saved old
 *            (row, column) and 0x2130e/0x21312 the new one, each time column
 *            last, and both use the same y * 64 + x indexing this function
 *            does.
 *
 * The colours are the ones the tank painter at 0x21f94 uses, which is where
 * their names come from: blink is toggled 1 <-> 0 every 30 ticks by the
 * flasher at 0x22066, the tank the display is following blinks 4 against 7,
 * and every other tank blinks 1 against 0.  This function does not test the
 * "is this tank alive" property (61) the painter does -- it only has a square
 * to go on, so it asks tnkat() which tank is standing on it.  tnkat()
 * returns the tank's number plus one, or zero for none, hence the + 1.
 *
 * No string literals are referenced.
 *
 * Flags: the baseline, plus c068 -c (c is a char in one byte, at the odd
 * frame offset -1) and c168 -@idx2d.  -@idx2d is new: it is the outer add of
 * a two-dimensional subscript, where the original compiles the row address
 * into the scratch register and makes the column index the accumulator.  See
 * the report; the flag is off by default and the corpus is unchanged without
 * it.
 */
#include "portab.h"

EXTERN VOID fillrec();			/* 0x29626 -- fill a rectangle */
EXTERN WORD tnkat();			/* 0x20762 -- which tank is on (row, col) */

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */
EXTERN BYTE terrcol[];			/* 0x337f6 -- terrain code to colour */
EXTERN BYTE blink;			/* 0x36f3a -- the flasher's phase */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */

VOID mapcell(y, x)
WORD	y;
WORD	x;
{
	BYTE	c;

	c = fldmap[y][x];
	if (c & 0x80) {
		if (tnkat(y, x) == curtank + 1)
			c = blink ? 4 : 7;
		else
			c = blink;
	} else
		c = terrcol[c & 0x7f];
	y += 8021;
	x += 8012;
	fillrec(y, x, y + 1, x + 1, c);
}
