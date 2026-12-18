/*
 * PGSTEP.C - step the variable pane's page, at 0x05636..0x056f0 (186 bytes).
 * One link a6 frame, no .data.
 *
 * pgstep(item) is the Next/Prev button procedure of runsim's test-run
 * dialog (pea 0x5636 twice at 0x503e/0x5072) and simchar() calls it for
 * the page keys: 3 steps forward, anything else back.  Only in simmode 3.
 * Pages run 1..6, and 7 (user variables past the sixteenth, numlbl being
 * their count and not the labels' despite its name) when numlbl > 16;
 * page 0 (no variable pane) is left alone and returns FALSE.  On a change
 * varlbls() redraws the label column.
 *
 * NAMES.  pgstep is runsim.c's coinage, adopted.  Declared BYTE: its
 * (BYTE) -1 return is move.b with no ext.w (runsim.c's EXTERN says WORD;
 * the address is only pushed there).  Ghidra lead: CTM_select_var_page.
 *
 * FLAGS: the base alone.  -W widens the return (6 mismatches) unless -1 is
 * also given; -K, -Q, -1, -@bconst, -@reldefer are inert.  This function
 * cannot share a command line with simchar.c: simchar needs -W and
 * breaks under -1.  Appended to batmenu.c it builds byte-identical under
 * batmenu's own line plus c168 -1 (c068 -s -T -L, as68 -D, c168 base -W -Q
 * -1: 1470 bytes at 0x5132, 0/0 mismatches) -- weak evidence only.
 */
#include "portab.h"
#include "commons.h"
#include "pgstep.h"
#include "runsim.h"
#include "shwcode.h"

BYTE pgstep(item)
WORD item;
{
	if (simmode != SM_TEST)
		return (0);
	if (item != RS_NEXT) {
		if (varpage > 1)
			varpage--;
		else if (varpage == 1)
			varpage = numlbl > 16 ? 7 : 6;
		else
			return (0);
	} else {
		if (varpage) {
			if (varpage == 6 && numlbl > 16)
				varpage++;
			else if (varpage >= 6)
				varpage = 1;
			else
				varpage++;
		} else
			return (0);
	}
	varlbls();
	return ((BYTE) -1);
}

