/*
 * TEPALPK.C - the terrain editor's tile-palette hit test and selection, at
 * 0x02a70..0x02c32 (450 bytes, three link a6 frames, no data).
 *
 *   0x2a70  tepalpk  142  the palette entry under panel point (y, x), -1
 *                         between cells (a WORD function: the -1 is move.w)
 *   0x2afe  tepalxy   76  panel position of palette entry n (4 per row,
 *                         scrolled by te6496); called only from tetilsl
 *   0x2b4a  tetilsl  232  select a tile: unmark the old, mark the new; in
 *                         pen mode lay it under the cursor; tecell()
 *
 * FILE BOUNDARIES.  tepalpk needs -q and -@rightvh (x - (8100 + col * 12 -
 * 1): the right operand first); teblock.c below cannot take them, and
 * tepalet.c above takes neither -@rightvh (23 mismatches) -- see teblock.c.
 * This file also stays byte-identical with tepalet.c's flags added.
 *
 * NAMES.  tepalpk and tetilsl are tedctl.c's provisional names, kept.
 * COINED: tepalxy.
 *
 * FLAGS: c068 -s -c; c168 base plus -W -K -P -@idx2d -@leftmd -@rightvh
 * -@rightnr.
 */
#include "portab.h"

#define BLKCELL(base, r, c)	(*((LONG) (c) + ((LONG) (r) * 5 + (base))))
#define BLOCK(n)		((LONG) (n) * 25 + blkbuf)

EXTERN WORD notedge();			/* 0x02368 -- temode.c: row and col in 1..62 */
EXTERN VOID teuprep();			/* 0x035a0 -- terundo.c: record the mode, snapshot the map */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID fldrc();			/* 0x204d0 -- viewport pixel -> square */
EXTERN VOID drwfld();			/* 0x2059e */
EXTERN VOID fldrdw();			/* 0x207d2 -- repaint one square as it stands */
EXTERN WORD max();			/* 0x30824 */
EXTERN WORD min();			/* 0x30840 */

EXTERN BYTE teptile;			/* 0x30c7e -- temode.c: the tile the pen last laid */
EXTERN BYTE *teinfnm[];			/* 0x30cba -- COINED, "MAP X" .. "BLOCK#" */
EXTERN BYTE *teinfvl[];			/* 0x30cce -- COINED, &curcol .. &teblk1 */
EXTERN BYTE te6496;			/* 0x36496 -- tedctl.c: the palette's top row */
EXTERN BYTE tetile;			/* 0x3649a -- temode.c: the current tile */
EXTERN BYTE temode;			/* 0x3649e -- terscr.c: 0 map, 1 blocks */
EXTERN BYTE teshblk;			/* 0x364a6 -- terscr.c: display blocks */
EXTERN BYTE tefdirt;			/* 0x364a8 -- temode.c: the map is dirty */
EXTERN BYTE teuop;			/* 0x364aa -- terundo.c: last undoable op */
EXTERN BYTE *blkbuf;			/* 0x364ac -- forty 25-byte terrain blocks */
EXTERN BYTE teblkno;			/* 0x364b0 -- tedctl.c: the current block */
EXTERN BYTE teplop;			/* 0x364b6 -- terundo.c: the editing tool */
EXTERN BYTE teblk1;			/* 0x364be -- COINED, teblkno + 1, "BLOCK#" */
EXTERN BYTE temapch;			/* 0x364c0 -- COINED, the square's terrain, "MAP#" */
EXTERN WORD mapx;			/* 0x38f1a -- viewport column, 0-based */
EXTERN WORD mapy;			/* 0x390d4 -- viewport row, 0-based */
EXTERN BYTE currow;			/* 0x390e2 -- viewport centre row */
EXTERN BYTE curcol;			/* 0x39142 -- viewport centre column */
EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

VOID tepalxy();

WORD tepalpk(y, x)
WORD	y;
WORD	x;
{
	BYTE	col;
	BYTE	row;

	col = (x - 8100) / 12;
	if (x - (8100 + col * 12 - 1) > 8)
		return (-1);
	row = (y - 8050) / 12;
	if (y - (8050 + row * 12 - 1) > 8)
		return (-1);
	return ((te6496 + row) * 4 + col);
}

VOID tepalxy(n, py, px)
BYTE	n;
WORD	*py;
WORD	*px;
{
	*py = 8050 + (n / 4 - te6496) * 12;
	*px = 8100 + (n % 4) * 12;
}

VOID tetilsl(old, new)
BYTE	old;
BYTE	new;
{
	WORD	y;
	WORD	x;

	if (old >= 0) {
		tepalxy(old, &y, &x);
		Tdraw(y, x, 2, 7);
	}
	if (new >= 0) {
		tetile = new;
		tepalxy(tetile, &y, &x);
		Tdraw(y, x, 2, 6);
		if (teplop == 0) {
			fldmap[currow][curcol] = tetile;
			drwfld(teshblk, (BYTE) -1);
		}
		tecell();
	}
	return;
}
