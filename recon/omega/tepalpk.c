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
#include "commons.h"
#include "coords.h"
#include "drwfld.h"
#include "fldrc.h"
#include "fldrdw.h"
#include "prntat.h"
#include "stdlib.h"
#include "tdraw.h"
#include "teblock.h"
#include "temode.h"
#include "tepalpk.h"
#include "terscr.h"
#include "terundo.h"

#define BLKCELL(base, r, c)	(*((LONG) (c) + ((LONG) (r) * 5 + (base))))
#define BLOCK(n)		((LONG) (n) * 25 + blkbuf)

WORD tepalpk(y, x)
WORD	y;
WORD	x;
{
	BYTE	col;
	BYTE	row;

	col = (x - AT(100)) / 12;
	if (x - (AT(100) + col * 12 - 1) > 8)
		return (-1);
	row = (y - AT(50)) / 12;
	if (y - (AT(50) + row * 12 - 1) > 8)
		return (-1);
	return ((te6496 + row) * 4 + col);
}

VOID tepalxy(n, py, px)
BYTE	n;
WORD	*py;
WORD	*px;
{
	*py = AT(50) + (n / 4 - te6496) * 12;
	*px = AT(100) + (n % 4) * 12;
}

VOID tetilsl(old, new)
BYTE	old;
BYTE	new;
{
	WORD	y;
	WORD	x;

	if (old >= 0) {
		tepalxy(old, &y, &x);
		Tdraw(y, x, TG_PANEL, TED_UNMARK);
	}
	if (new >= 0) {
		tetile = new;
		tepalxy(tetile, &y, &x);
		Tdraw(y, x, TG_PANEL, TED_MARK);
		if (teplop == TEP_COPY) {
			fldmap[currow][curcol] = tetile;
			drwfld(teshblk, (BYTE) -1);
		}
		tecell();
	}
	return;
}
