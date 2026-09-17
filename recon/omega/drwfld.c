/*
 * DRWFLD.C - draw the 9x9 tactical viewport, at 0x2059e.
 *
 * One function, 402 bytes, one link a6 frame and no tail gap.  Committed
 * drwdisp.c (0x2167c) declares it at this address and calls
 * drwfld(0, (BYTE) -1) followed by drwtnks() in its view-0 arm, which fixes
 * the two arguments: a WORD and a BYTE, the BYTE meaning "present when
 * done".  Nineteen call sites; sixteen of them are in the scenario editor
 * below 0x3800 and pass the byte at 0x364a6 as the first argument.
 *
 * The surface is the character viewport, not the 64x64 colour-block map:
 * the rectangle it clears, fillrec(8013, 8008, 8085, 8080, 0), is nine
 * squares of eight units from the (8013, 8008) origin fldxy() (0x20518)
 * uses, and the per-square corner it walks -- y from 8021 in steps of 8,
 * x from 8008 in steps of 8 -- is exactly what fldxy() computes for
 * (vwtop() + j, vwleft() + i), since fldxy adds one to the row before
 * scaling.  The loop bounds are inview()'s (0x203b4) two halves written out:
 * vwtop() <= row < vwtop() + MAPVIEW and likewise for col, with
 * vwtop()/vwleft() (0x204b0, 0x20490) both max(n - MAPVIEW / 2, -3) of the
 * followed tank's square.  The window overhangs the map at the edges, so every
 * square is put through the bounds test at 0x2037a -- row and col both
 * 0..63 -- before fldmap[][] is touched.  Bit 7 of the cell is the "a tank
 * stands here" flag, so the glyph is the low seven bits, drawn in colour 3
 * the way committed drwtank.c draws a single square.
 *
 * 0x202ac is the option-word query.  Bit 4 with bit 16 clear turns the
 * square marker on, and bit 8 then chooses what is marked: with it clear
 * the one square the view is centred on, with it set every square that
 * carries a cybertank.  The marker itself is 0x20556, which takes a square,
 * runs it through fldxy() and fills the eight-by-eight cell in colour 129.
 *
 * Names I had to coin, all three unattested in committed code:
 *   onmap  0x2037a  row and col both inside 0..63.  Also called by fldrdw
 *                   (0x207d2) and fldset (0x208b6), the two routines that
 *                   repaint or write a single square.
 *   fldmark  0x20556  highlight one square: fldxy() then fillrec() of the
 *                   cell in colour 129.  Two call sites, here and 0x3218.
 *   drwblk 0x2454   draw the current terrain block.  The editor's 1000-byte
 *                   buffer at 0x364ac is forty 25-byte entries indexed by
 *                   the byte at 0x364b0, and this draws one of them as a
 *                   5x5 patch of glyphs, either over the viewport near the
 *                   cursor or in the panel at (8052, 8104).  The binary's
 *                   own strings carry the vocabulary -- "Blocks", "BLOCK#",
 *                   "Display Blocks", "Clear Block", "Block Plop" -- so
 *                   "block" is the game's word, not mine, and 0x364a6 is
 *                   the display-blocks flag this function's first argument
 *                   carries.
 *
 * No string literals are referenced.
 *
 * Flags: the baseline plus c068 -c and -@idx2d and -@notcc.  -c packs the
 * three BYTE locals one to a byte, which is what makes the frame 16 and
 * puts c at the odd offset -13.  -@idx2d is mapcell's and drwtank's flag,
 * for fldmap[row][col].  -@notcc is new and is described in the report: -v's
 * "a value just produced is its own condition" does not reach inside a !,
 * and the byte a && leaves at its join is only promised when both arms left
 * one.  The image has exactly two sites for the first half, 0x205bc here
 * and 0x20740 in fldvis, and they are the only tst.w/seq pairs in it.
 */
#include "portab.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "drwbeg.h"
#include "drwfld.h"
#include "drwshow.h"
#include "fillrec.h"
#include "fldmark.h"
#include "onmap.h"
#include "optchk.h"
#include "tdraw.h"
#include "teblock.h"
#include "vwleft.h"
#include "vwtop.h"

VOID drwfld(blocks, show)
WORD	blocks;
BYTE	show;
{
	WORD	row;
	WORD	col;
	WORD	trow;
	WORD	lcol;
	WORD	y;
	WORD	x;
	BYTE	c;
	BYTE	mark;
	BYTE	mode;

	mark = optchk(OPT_TERRED) && !optchk(OPT_PLOP);
	mode = optchk(OPT_BLOCKS);
	drwbeg();
	fillrec(AT(13), AT(8), AT(85), AT(80), CLR_BLACK);
	for (row = trow = vwtop(), y = AT(21); row < trow + MAPVIEW;
	     row++, y += 8)
		for (col = lcol = vwleft(), x = AT(8); col < lcol + MAPVIEW;
		     col++, x += 8)
			if (onmap(row, col)) {
				c = fldmap[row][col];
				Tdraw(y, x, TG_TERRAIN, c & FM_CODE);
				if (mark) {
					if ((mode == 0 && row == currow && col == curcol)
					 || (mode == 1 && (c & FM_TANK)))
						fldmark(row, col);
				}
			}
	if (blocks)
		drwblk(0);
	if (show)
		drwshow();
	return;
}
