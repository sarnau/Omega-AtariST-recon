/*
 * TNKSTEP.C - point the followed tank in one of the eight compass
 * directions and drive it one square, at 0x21b20.
 *
 * One function, 502 bytes, one link a6 frame and no tail gap.  One call
 * site, 0x8718, in the battle screen's direction-key handler at 0x865c:
 * that routine turns the key into dir = key - 3, and when the panel mode
 * word at 0x36770 is 1 it only rewrites the two heading registers, while
 * otherwise -- and only if register 61 of the current tank is clear -- it
 * calls this function with dir and then copies registers 23 and 22 into
 * 21 and 20, the previous-position pair.  A single word argument.
 *
 * Registers, all read and written through INVGet 0x2cdde / its setter at
 * 0x2ce54: 23 is the tank's row, 22 its column (that is what tnkat()
 * matches on -- see mapcell.c), and 19 and 62 are the two headings the
 * tank painter takes; 0x2031a loads exactly 23, 22, 19, 62 into the four
 * globals 0x36f40, 0x36f36, 0x36f38, 0x36f42 that shwtank() then hands to
 * the sprite routine at 0x2178e.  This function sets both headings to dir
 * unconditionally, before it knows whether the move is possible.
 *
 * currow 0x390e2 and curcol 0x39142 are BYTEs: the cached position of the
 * tank the display follows.  0x211ca sets curtank and then fills them from
 * registers 23 and 22, so on entry they equal row and col; ctlbump()
 * 0x10d0 is what moves the tank and refreshes them, which is why the two
 * INVSet calls after it write currow and curcol rather than ny and nx.
 * ctlbump(axis, delta) nudges one control axis: axis 2 drives the variable
 * at 0x38f1a and axis 3 the one at 0x390d4, the pair 0x21d16 seeds from
 * (curcol - 1, currow - 1), so 3 is the row axis and 2 the column axis.
 *
 * fldstep() 0x21a3c is the compass step: with dir in 0..7 it writes
 * *ny = row + 0x338bc[dir] and *nx = col + 0x338ac[dir] -- the two
 * eight-word tables are dy {-1,-1,0,1,1,1,0,-1} and dx {0,1,1,1,0,-1,-1,
 * -1}, so 0 is north -- clamps against the limit pair 0x338a0/0x338a6
 * chosen by its sixth argument (2 gives 1..63, the battlefield), and
 * answers TRUE or restores the input.  fldok() 0x21904 then asks whether
 * that square will take this tank: bit 7 of the cell set and tnkat() - 1
 * naming a different tank refuses it, as does either team's start square
 * (strty 0x39033 / strtx 0x39035) and any of the twenty terrain codes at
 * 0x3388c.
 *
 * The two cell edits are the fldocc.c idiom, written the same way round
 * for the same reason: the row half compiles into d1 and the column lands
 * in the accumulator, which is ct_bopright, so the hard half has to be on
 * the right in the source.  No string literals are referenced.
 *
 * Flags: the group baseline, plus c068 -c (ok is a char in one byte, at
 * the odd frame offset -11) and c168 -U -@right -W.  -U -@right is exactly
 * the fldocc.c pair and covers both cell edits; -W keeps the ext.w on the
 * (BYTE) -1 handed to shwtank(), as in mnurun and bigwait.  -K and -@idx2d
 * are inert here, so neither is set.
 */
#include "portab.h"
#include "commons.h"
#include "dlgtone.h"
#include "drwshow.h"
#include "drwstrt.h"
#include "drwtnks.h"
#include "dspmode.h"
#include "fldok.h"
#include "fldstep.h"
#include "invget.h"
#include "shwtank.h"
#include "tedctl.h"
#include "terscr.h"
#include "tnkrec.h"
#include "tnkstep.h"

VOID tnkstep(dir)
WORD	dir;
{
	WORD	odir;
	WORD	row;
	WORD	col;
	WORD	ny;
	WORD	nx;
	BYTE	ok;

	ok = 0;
	odir = INVGet(curtank, R_TANKDIR);
	INVSet(curtank, R_TANKDIR, dir);
	INVSet(curtank, R_DRAWDIR, dir);
	row = INVGet(curtank, R_TANKY);
	col = INVGet(curtank, R_TANKX);
	if (fldstep(currow, curcol, dir, &ny, &nx, 2)) {
		if (fldok(ny, nx, curtank)) {
			ok = -1;
			*(col + fldmap[row]) &= 0x7f;
			if (ny - row)
				ctlbump(TE_MAPY, ny - row);
			if (nx - col)
				ctlbump(TE_MAPX, nx - col);
			INVSet(curtank, R_TANKY, currow);
			INVSet(curtank, R_TANKX, curcol);
			*(curcol + fldmap[currow]) |= 0x80;
			if (dspmode() == DV_CLOSE) {
				drwshow();
				drwtnks();
				drwstrt();
			}
		} else if (odir != dir)
			shwtank(curtank, (BYTE) -1);
	}
	if (!ok)
		beep();
}
