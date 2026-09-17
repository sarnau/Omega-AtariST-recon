/*
 * RDSCAN.C - read scantbl.dat and step the battle count, at
 * 0x05a5a..0x05b20 (198 bytes), and 8 bytes of .data at 0x31194.
 * Two link a6 frames, no tail gap.
 *
 *   0x05a5a  rdscan   56  fileproc's read callback for scantbl.dat (0x4a6e)
 *   0x05a92  batladj 142  the "Set number of battles" count's step procedure
 *
 * rdscan points scantbl (doscan.c) at the memory pool and reads 1024 bytes
 * into it.  batladj(item, delta) turns a step of +-2 into +-5, clamps
 * batlsel to 0..99 and prints it plus one at 11995,11996 -- as the two
 * arrow glyphs 0x18 0x19 at 99.  Its callers are the set-battles dialog
 * (pea 0x5a92 at 0x5c5c, with pea batlsel) and the jsrs at 0x5ba8 and 0x5c48,
 * below this range's end, which call it with (0, 0) to redraw.
 *
 * NAMES.  rdscan is runsim.c's coinage, adopted.  COINED: batladj 0x5a92,
 * batlsel 0x36748 (bss; the dialog's value, batltot - 1 on entry at
 * 0x5c3e).  Ghidra leads: fileio_read_scantbl_dat,
 * CSM_battle_count_up_down.
 *
 * FLAGS: the base plus c168 -Q (the ?: string is lea/move.l a0,d0 before
 * the push).  Drop -Q: 15 mismatches.  Inert: -1, -W -1, -@bconst,
 * -@reldefer.  -K gives cmpi for the Fread check (1); -W alone widens the
 * return (57).
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "dialog.h"
#include "osbind.h"
#include "prntat.h"
#include "rdscan.h"
#include "setbatl.h"
#include "slider.h"
#include "stdlib.h"
#include "txtprnt.h"

/*
 * This file's own bss (c068 -G), in the image's order: 0x36748..0x3674a.
 */
WORD batlsel;			/* 0x36748 */

BYTE rdscan(fh)
WORD fh;
{
	scantbl = mempool;
	if (Fread(fh, scantbl, 1024) != 1024)
		return (0);
	return ((BYTE) -1);
}

VOID batladj(item, delta)
WORD item;
WORD delta;
{
	if (delta == SL_PAGEFWD)
		delta = SB_PAGE;
	else if (delta == SL_PAGEBACK)
		delta = -SB_PAGE;
	batlsel = max(0, min(SB_NBATTLE - 1, batlsel + delta));
	prntat(AT_MID(-5), AT_MID(-4), TX_INVERSE,
	       batlsel >= SB_NBATTLE - 1 ? "\030\031" : "%2d", batlsel + 1);
}
