/*
 * FLDOCC.C - mark a battlefield square as occupied, at 0x221e4.
 *
 * The battlefield is the 64x64 byte grid at 0x39f0e: 4096 cells, one byte
 * each, the row index scaled by 64.  The map reset at 0x2041a walks all
 * 4096 with andi.b #127, and the random-placement loop at 0x21540 draws
 * its candidates from rand(62)+1 in both axes, so row 0 / row 63 and
 * column 0 / column 63 are the wall border and 1..62 is the playable
 * interior.
 *
 * Bit 7 of a cell says a tank is standing on it; the low seven bits are
 * the terrain code.  The single-cell repaint at 0x22126, the next
 * function in this module, reads the same cell and splits on exactly that
 * bit: with bit 7 set it asks 0x20762 which tank is at (row, col) -- that
 * routine scans the tanks for one whose register 23 equals the row and
 * whose register 22 equals the column -- and paints the tank's colour,
 * otherwise it masks the byte with 0x7f and looks the terrain colour up
 * in the table at 0x337f6.  The move code in the module below inlines the
 * same pair: ori.b #128 into the new cell at 0x212ce and 0x21670 and
 * 0x21cc0, andi.b #127 out of the old one at 0x212ec and 0x21c1a.
 *
 * So this function is the "a tank is here" primitive, and the argument
 * order is row then column: the first argument is the one scaled by 64,
 * and it is the one 0x22126 hands to fillrec as y1 (fillrec(y1, x1, y2,
 * x2, colour), and 0x22126 calls fillrec(row+8021, col+8012, row+8022,
 * col+8013, colour)).
 *
 * One call site, 0x1c23c, in the per-tank setup loop at 0x1c120.  For
 * each tank it writes the start row into register 23 and the start column
 * into register 22 and then marks that square here; a start row of 64 or
 * more means "no fixed square", and that tank goes to the random placer
 * at 0x21540 instead.
 *
 * The add is written the unusual way round -- the column on the left of
 * the row pointer -- because that is what the object says: the row half
 * is compiled first and into the *next* register (d1), the column lands
 * in the accumulator (d0), and the add is add.l d1,d0.  That is the
 * ct_bopright body, which only stands for a hard *right* operand, so the
 * hard half has to be on the right in the source.  Writing it the plain
 * way, fldmap[row][col], compiles the row half into d0 and the column
 * into d1 and no flag in the set moves it.  The same shape -- move.w
 * (a6), asl.w #6, lea, ext.l, add.l a0, move.w (a6), ext.l, add.l d1,d0,
 * movea.l d0,a0 -- is what every other cell access in the two modules
 * around this one has, so it is one idiom used throughout, most likely a
 * macro in a shared header.
 */
#include "portab.h"

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- 64 rows of 64 cells */

VOID fldocc(row, col)
WORD row;
WORD col;
{
	*(col + fldmap[row]) |= 0x80;
}
