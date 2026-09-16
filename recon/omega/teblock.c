/*
 * TEBLOCK.C - the terrain editor's block drawing, plops and cell info, at
 * 0x02454..0x02a70 (1564 bytes, six link a6 frames), and its one literal,
 * "%03d" at 0x30da2 -- directly before terundo.c's data.
 *
 *   0x2454  drwblk   388  draw the current 5x5 block over the viewport
 *                         around the cursor (clipped), or in the panel
 *   0x25d8  teblkpl  300  "Block Plop" (undo op 7): lay the block's cells
 *                         around the cursor, border squares excepted
 *   0x2704  tepaint  274  "Tile Plop" (undo op 5): lay the current tile on
 *                         the square under a viewport point
 *   0x2816  telabls   76  the five info labels "MAP X" .. "BLOCK#"
 *   0x2862  tecell   150  the five info values, "%03d" each
 *   0x28f8  temapsc  376  move the cursor count squares; with the pen in
 *                         map mode lay the tile on each (undo op 6)
 *
 * .data: the five label arrays telmx .. telblk (0x30d82, see below), then
 * "%03d".
 *
 * FILE BOUNDARIES.  Built with tepalpk.c's three functions as one file,
 * the range needs c168 -q for tepalpk; temode.c below cannot take -q (4
 * mismatches), and tepalet.c above breaks under tepalpk's -@rightvh.  Split
 * at 0x2a70, this half builds without -q and without any -@right flag, and
 * tepalpk.c with them: the flags put a file boundary at 0x2a70.  This half
 * concatenates byte-identically with temode.c under the union of their
 * command lines -- weak evidence that it continues temode.c's file.
 *
 * NAMES.  drwblk is drwfld.c's; tepaint and temapsc tedctl.c's, telabls and
 * tecell terscr.c's (provisional there, kept).  COINED: teblkpl (tedctl.c's
 * placeholder te25d8); data teblk1 0x364be ("BLOCK#"), temapch 0x364c0
 * ("MAP#"), teinfnm 0x30cba and teinfvl 0x30cce (the label and value
 * pointer tables in the editor's table block).  BLKCELL and BLOCK are
 * temode.c's and tefile.c's macros.
 *
 * FLAGS: c068 -s -c; c168 base WITHOUT -q, plus -W -K -Y -M -P -@idx2d
 * -@leftmd -@scrword -@relzasg -@asgext -@idxl3 and two new ones:
 *   -@eqbyte   temapsc's `currow += step': move.b / add.b, no ext.w (the
 *              image's only such pair, 0x298c and 0x2998)
 *   -@asgxadr  `(c = BLKCELL(...)) >= 0': with -@asgext the block address
 *              is built first, keeping its own widenings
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

/*
 * The five info labels teinfnm points at (terscr.c), 0x30d82..0x30da1:
 * named arrays, because they lie after tefile.c's literals and before this
 * file's "%03d", where no literal of terscr.c's can be.  COINED.
 */
BYTE telmx[] = "MAP X";			/* 0x30d82 */
BYTE telmy[] = "MAP Y";			/* 0x30d88 */
BYTE telmap[] = "MAP#";			/* 0x30d8e */
BYTE teltile[] = "TILE#";		/* 0x30d94 */
BYTE telblk[] = "BLOCK#";		/* 0x30d9a */

EXTERN BYTE teptile;			/* 0x30c7e -- terscr.c: the tile the pen last laid */
EXTERN BYTE *teinfnm[];			/* 0x30cba -- terscr.c: telmx .. telblk */
EXTERN BYTE *teinfvl[];			/* 0x30cce -- terscr.c: &curcol .. &teblk1 */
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

VOID tecell();

VOID drwblk(panel)
BYTE	panel;
{
	BYTE	row;
	BYTE	col;
	BYTE	c;
	WORD	y;
	WORD	x;
	WORD	c0;
	WORD	c1;
	WORD	r0;
	WORD	r1;

	y = 8029;
	x = 8024;
	c0 = 0;
	c1 = 4;
	r0 = 0;
	r1 = 4;
	if (panel) {
		y = 8052;
		x = 8104;
	} else {
		c0 = max(3 - curcol, 0);
		c1 = min(64 - curcol, 4);
		r0 = max(3 - currow, 0);
		r1 = min(64 - currow, 4);
	}
	for (row = r0; row <= r1; row++)
		for (col = c0; col <= c1; col++)
			if ((c = BLKCELL(BLOCK(teblkno), row, col)) >= 0)
				Tdraw(y + (row + 1) * 8, x + col * 8, 3, c);
	return;
}

VOID teblkpl()
{
	BYTE	row;
	BYTE	col;
	BYTE	i;
	BYTE	j;
	BYTE	c;

	teuop = 7;
	teuprep();
	for (i = 0; i < 5; i++)
		for (j = 0; j < 5; j++)
			if ((c = BLKCELL(BLOCK(teblkno), i, j)) >= 0) {
				row = currow - 2 + i;
				col = curcol - 2 + j;
				if (notedge(row, col))
					fldmap[row][col] = c;
			}
	drwfld(teshblk, (BYTE) -1);
	tefdirt = -1;
}

VOID tepaint(y, x)
WORD	y;
WORD	x;
{
	WORD	col;
	WORD	row;

	teuop = 5;
	teuprep();
	fldrc(y, x, &row, &col);
	if (notedge(row, col) && row >= mapy - 3 && row < mapy + 6
	 && col >= mapx - 3 && col < mapx + 6) {
		if (fldmap[row][col] == tetile) {
			return;
		}
		fldmap[row][col] = tetile;
		fldrdw(row, col, 0);
		tefdirt = -1;
		if (row == currow && col == curcol)
			tecell();
	}
}

VOID telabls()
{
	WORD	i;
	WORD	y;

	for (i = 0, y = 8012; i < 5; i++, y += 7)
		prntat(y, 8104, 16, teinfnm[i]);
	return;
}

VOID tecell()
{
	WORD	y;
	WORD	i;

	temapch = fldmap[currow][curcol] & 0x7f;
	teblk1 = teblkno + 1;
	for (i = 0, y = 8012; i < 5; i++, y += 7)
		prntat(y, 8136, 16, "%03d", *teinfvl[i]);
}

VOID temapsc(dir, count, draw, show)
BYTE	dir;
BYTE	count;
BYTE	draw;
BYTE	show;
{
	BYTE	vert;
	WORD	i;
	WORD	pos;
	BYTE	step;

	vert = 0;
	if (dir == 8 || dir == 4) {
		vert = -1;
		pos = currow;
	} else
		pos = curcol;
	step = (dir == 8 || dir == 2) ? -1 : 1;
	for (i = 0; i < (count & 0xff); i++) {
		if ((pos = pos + step) > 0 && pos < 63) {
			if (vert)
				currow += step;
			else
				curcol += step;
			if (draw && temode == 0 && teplop == 0) {
				if (tetile != teptile || teuop == 26) {
					teuop = 6;
					teuprep();
					teptile = tetile;
				}
				fldmap[currow][curcol] = tetile;
				tefdirt = -1;
			}
		} else
			break;
	}
	drwfld(teshblk, show);
	if (draw)
		tecell();
	return;
}

