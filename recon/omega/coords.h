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

#define AT(n)		(8000 + (n))	/* half cells from the top or left */
#define AT_FAR(n)	(10000 + (n))	/* from the bottom or right; n <= 0 */
#define AT_MID(n)	(12000 + (n))	/* from the centre */

#define CELL(n)		(2000 + (n))	/* whole cells from the top or left */
#define CELL_FAR(n)	(4000 + (n))	/* from the bottom or right */
					/* (6000 + n: from the centre) */

/*
 * An extent, as scalrel() adds it to a corner: above 3000 in half cells,
 * above 1000 in whole cells (2000 + n), pixels otherwise.
 */
#define HALVES(n)	(4000 + (n))

#endif
