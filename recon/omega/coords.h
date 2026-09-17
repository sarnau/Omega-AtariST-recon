/*
 * COORDS.H - the logical screen coordinates scalexy() (keyget.c) reads.
 *
 * Every drawing and dialog call takes its corner this way, so one layout
 * fits all three resolutions.  A value up to 1000 is pixels; above that it
 * is cells counted from an anchor: the top or left edge, the bottom or right
 * edge, or the centre.  A cell is 8 pixels, or 4 in low resolution.  The
 * screens use half cells almost everywhere.
 *
 * AT(18) is 18 half cells from the top (or left), AT_FAR(-12) 12 back from
 * the bottom (or right), AT_MID(-64) 64 before the centre.
 */
#ifndef COORDS_H
#define COORDS_H

/*
 * Each anchor is a base; the decoders take anything within CO_SPAN of it
 * as counted from that anchor.  A cell is CELLPX pixels, CELLPX_LOW in
 * low resolution (iscolor).
 */
#define CO_SPAN		1000
#define CO_CELL		2000	/* whole cells */
#define CO_CELLFAR	4000
#define CO_CELLMID	6000
#define CO_HALF		8000	/* half cells */
#define CO_HALFFAR	10000
#define CO_HALFMID	12000
#define CELLPX		8
#define CELLPX_LOW	4

#define AT(n)		(CO_HALF + (n))	/* half cells from the top or left */
#define AT_FAR(n)	(CO_HALFFAR + (n)) /* from the bottom/right, n <= 0 */
#define AT_MID(n)	(CO_HALFMID + (n)) /* from the centre */

#define CELL(n)		(CO_CELL + (n))	/* whole cells from the top or left */
#define CELL_FAR(n)	(CO_CELLFAR + (n)) /* from the bottom or right */
#define CELL_MID(n)	(CO_CELLMID + (n)) /* from the centre */

/*
 * An extent, as scalrel() adds it to a corner: near EX_HALF in half cells,
 * near EX_CELL in whole cells, pixels otherwise.
 */
#define EX_CELL		2000
#define EX_HALF		4000
#define HALVES(n)	(EX_HALF + (n))

/*
 * A character, and so a text line's height, is CHR half cells; text rows
 * and columns scale by it (or shift by CHRSH).
 */
#define CHR		4
#define CHRSH		2

/*
 * A title plate's width (pnltitl, the menu bar, the syntax buttons): the
 * text and a character either side.
 */
#define TITLEW(n)	((n) * CHR + 2 * CHR)

#endif
