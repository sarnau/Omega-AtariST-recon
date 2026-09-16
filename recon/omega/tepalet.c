/*
 * TEPALET.C - the terrain editor's palette and its block-copy marks, at
 * 0x02c32..0x03224 (1522 bytes, five link a6 frames, no tail gap).
 *
 *   0x2c32  tepalet  240  draw the palette: in battlefield mode the sixteen
 *                         tiles of rows te6496..te6496+3 in a 4x4 grid at
 *                         (8058 + 12i, 8100 + 12j), then the tile cursor;
 *                         in blocks mode clear the panel and draw the
 *                         current block; present if show
 *   0x2d22  tepalsc  240  pick palette row n (battlefield mode: scroll so n
 *                         is one of the four rows shown and move tetile to
 *                         row n, same column) or block n (blocks mode:
 *                         redraw the map if the tool is 1 and it changed);
 *                         then redraw the palette and tecell()
 *   0x2e12  temkext  294  the bounding box of the marked squares (bit 7 of
 *                         fldmap, rows and columns 1..62) and their count
 *   0x2f38  tecpblk  414  "Copy Block": the marked squares, at most 5x5,
 *                         into the current block (-1 elsewhere), undoable as
 *                         teuop 10; clear the marks, redraw, blocks dirty
 *   0x30d6  temark   334  a click on the map in the marking tool: toggle
 *                         the mark on the square under viewport point (y, x);
 *                         beep off the border or if the marks would no
 *                         longer fit a 5x5 block
 *
 * CALLERS (jsr scan and a longword scan of text+data).  tepalet: 0xef4
 * (terscr), 0x1d84, 0x1ea2 (tefile/temode), 0x2dfa and 0x30c2 here, 0x36f4
 * (terundo).  tepalsc: 0x128c (tedctl's ctlbump).  temkext: 0x2f40 and
 * 0x315a, both here -- a private helper.  tecpblk: 0x12da and 0x14a2
 * (tedctl).  temark: 0x13ee (tedctl's teclik, with r and c from
 * unscale() + 8000, i.e. a viewport point, which fldrc turns into a square).
 * No string literals and no .data of its own.
 *
 * NAMES.  Adopted: tepalet (terscr.c's PROVISIONAL), tepalsc (tedctl.c's
 * PROVISIONAL), and every data name from its committed declarer -- te6496
 * and teblkno are tedctl.c's.
 * COINED: temkext, tecpblk (terundo.c's op 10 is "Undo Copy Block"), temark;
 * tedctl.c declares the last two as te2f38 and tetilpl ("lay a tile"), which
 * 0x30d6 does not do -- it toggles bit 7, the mark tecpblk collects.
 * PROVISIONAL callee: tetilsl 0x2b4a (tedctl.c's).  struct tmark is this
 * file's: temkext fills six bytes (memset(e, 6, 0)), the sixth unused.
 *
 * FLAGS: c068 -s -c; c168 base WITHOUT -q, plus -W -@addk -@idx2d -P -4
 * -@scrword -@reldefer -@bconst -U and two new ones, -@pstext and -@idxl3;
 * as68 base.
 *   no -q      8100 + j * 12 loads the constant before the product (-q
 *              with -@leftmd gives the same bytes)
 *   -c         the BYTE locals one to a byte (frames -4, -2, -6, -8, -12)
 *   -W         (BYTE) -1 arguments keep their ext.w
 *   -@addk     8050 + i * 12 + 0 + 8 adds the zeros
 *   -@idx2d    fldmap[r][c]
 *   -P -@scrword  the promoted byte of a byte-minus-byte goes through d3,
 *              but not fldmap[row][col]'s word column
 *   -4         e.tm_rows + (e.tm_row - row) widens the left after the right
 *   -@reldefer j < e.tm_col + e.tm_cols widens j after the sum
 *   -@bconst   minr = minc = 63 loads move.b #63
 *   -U         the block address is added up in d1/d2 above the value in d0
 *   -@pstext   NEW: Tdraw(..., n++) is move.b / addq.b / ext.w; the kit
 *              pushes the byte unwidened
 *   -@idxl3    NEW: BLKCELL(BLOCK(teblkno), i - r, j - c) -- -@addzvh's body
 *              where the row and column are not constants (it also covers
 *              the memset's constant one, so -@addzvh is not needed)
 *
 * SHAPE.  tepalet and temkext end in an if and carry an explicit return:
 * its branch to the epilogue is the nop before unlk (0x2d1c, 0x2f32).
 */
#include "portab.h"

EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID drwbeg();			/* 0x20470 */
EXTERN VOID drwshow();			/* 0x2044a */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID drwfld();			/* 0x2059e */
EXTERN VOID fldclr();			/* 0x2041a -- clear bit 7 of all 4096 cells */
EXTERN VOID fldrc();			/* 0x204d0 -- viewport pixel -> square */
EXTERN VOID fldmark();			/* 0x20556 -- highlight one square */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN VOID memset();			/* 0x308d4 -- memset(p, n, c) */
EXTERN WORD notedge();			/* 0x02368 -- temode.c: row and col in 1..62 */
EXTERN VOID drwblk();			/* 0x02454 -- draw the current terrain block */
EXTERN VOID tecell();			/* 0x02862 -- PROVISIONAL (terscr.c) */
EXTERN VOID tetilsl();			/* 0x02b4a -- PROVISIONAL (tedctl.c), select a tile (old, new) */
EXTERN VOID teuprep();			/* 0x035a0 -- terundo.c: record the mode, snapshot the map */

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank (here: marked), bits 0..6 terrain */
EXTERN BYTE te6496;			/* 0x36496 -- tedctl.c: the palette's top row */
EXTERN BYTE tetile;			/* 0x3649a -- temode.c: the current tile */
EXTERN BYTE temode;			/* 0x3649e -- terscr.c: 0 map, 1 blocks */
EXTERN BYTE tebdirt;			/* 0x364a4 -- temode.c: blocks changed */
EXTERN BYTE teshblk;			/* 0x364a6 -- terscr.c: display blocks */
EXTERN BYTE teuop;			/* 0x364aa -- terundo.c: last undoable op */
EXTERN BYTE *blkbuf;			/* 0x364ac -- forty 25-byte terrain blocks */
EXTERN BYTE teblkno;			/* 0x364b0 -- tedctl.c: the current block */
EXTERN BYTE teplop;			/* 0x364b6 -- terundo.c: the editing tool */

/*
 * One cell of a 5x5 terrain block, given the block's first byte -- temode.c's
 * and tefile.c's macros, verbatim.
 */
#define BLKCELL(base, r, c)	(*((LONG) (c) + ((LONG) (r) * 5 + (base))))
#define BLOCK(n)		((LONG) (n) * 25 + blkbuf)

/*
 * The marked squares' bounding box: top row, left column, height, width,
 * and how many squares are marked.
 */
struct tmark {
	BYTE	tm_row;
	BYTE	tm_col;
	BYTE	tm_rows;
	BYTE	tm_cols;
	BYTE	tm_n;
	BYTE	tm_pad;
};

VOID tepalet(show)
BYTE	show;
{
	BYTE	i;
	BYTE	j;
	BYTE	n;

	drwbeg();
	if (temode == 0) {
		for (i = 0, n = te6496 * 4; i < 4; i++)
			for (j = 0; j < 4; j++)
				Tdraw(8050 + i * 12 + 0 + 8, 8100 + j * 12 + 0, 3, n++);
		tetilsl(-1, tetile);
	} else {
		fillrec(8052, 8104, 8092, 8144, 0);
		drwblk((BYTE) -1);
	}
	if (show)
		drwshow();
	return;
}

VOID tepalsc(n)
WORD	n;
{
	BYTE	redraw;

	redraw = (BYTE) -1;
	drwbeg();
	if (temode == 0) {
		tetilsl(tetile, -1);
		if (n < te6496)
			te6496 = n;
		else if (n > te6496 + 3)
			te6496 = n - 3;
		tetile = n * 4 + tetile % 4;
	} else {
		if (n != teblkno) {
			teblkno = n;
			if (teplop == 1)
				drwfld(teshblk, 0);
		} else
			redraw = 0;
	}
	if (redraw) {
		tepalet(0);
		tecell();
	}
	drwshow();
}

VOID temkext(e)
struct tmark *e;
{
	BYTE	r;
	BYTE	c;
	BYTE	minr;
	BYTE	minc;
	BYTE	maxr;
	BYTE	maxc;

	memset(e, 6, 0);
	for (r = 1, minr = minc = 63, maxr = maxc = 0; r < 63; r++)
		for (c = 1; c < 63; c++)
			if (fldmap[r][c] & 0x80) {
				e->tm_n++;
				if (r < minr)
					minr = r;
				if (r > maxr)
					maxr = r;
				if (c < minc)
					minc = c;
				if (c > maxc)
					maxc = c;
			}
	if (e->tm_n) {
		e->tm_row = minr;
		e->tm_col = minc;
		e->tm_rows = maxr - minr + 1;
		e->tm_cols = maxc - minc + 1;
	}
	return;
}

VOID tecpblk()
{
	BYTE	i;
	BYTE	j;
	struct tmark e;

	temkext(&e);
	if (!e.tm_n) {
		return;
	}
	teuop = 10;
	teuprep();
	memset(&BLKCELL(BLOCK(teblkno), 0, 0), 25, -1);
	for (i = e.tm_row; i < e.tm_row + e.tm_rows; i++)
		for (j = e.tm_col; j < e.tm_col + e.tm_cols; j++)
			if (fldmap[i][j] & 0x80)
				BLKCELL(BLOCK(teblkno), i - e.tm_row, j - e.tm_col) =
				    fldmap[i][j] & 0x7f;
	fldclr();
	drwfld(teshblk, 0);
	tepalet((BYTE) -1);
	tebdirt = -1;
}

VOID temark(y, x)
WORD	y;
WORD	x;
{
	WORD	col;
	WORD	row;
	struct tmark e;
	BYTE	dr;
	BYTE	dc;

	fldrc(y, x, &row, &col);
	if (!notedge(row, col)) {
		beep();
		return;
	}
	if (fldmap[row][col] & 0x80)
		fldmap[row][col] &= 0x7f;
	else {
		temkext(&e);
		if (e.tm_n) {
			dr = row >= e.tm_row ? row - e.tm_row + 1 : e.tm_rows + (e.tm_row - row);
			dc = col >= e.tm_col ? col - e.tm_col + 1 : e.tm_cols + (e.tm_col - col);
			if (dr > 5 || dc > 5) {
				beep();
				return;
			}
		}
		fldmap[row][col] |= 0x80;
	}
	fldmark(row, col);
}
