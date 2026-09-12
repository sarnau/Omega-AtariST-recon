/*
 * ENDBATL.C - score a finished battle, at 0x1c7a4.
 *
 * One function, 322 bytes, one link a6,#-4 frame, no tail gap.  Its only
 * caller is 0x5966, the per-frame battle driver: it steps the battle
 * (0x1c496), asks 0x1c754 whether the battle is over, and on yes calls this,
 * advances batlcur and goes on to 0x1c8e6.  0x1c754 and 0x1c8e6 are other
 * agents' targets this round, so any name for either is provisional.
 *
 * Two passes.  The first awards the win.  Register 40 is the victory count --
 * promo.c reads INVGet(0, 40) and prints it as "%d out of 10 victories" -- and
 * a tank collects one when it is still standing (register 61 is 0; tnkat.c
 * records that -1 is the only value ever written there), when its own
 * operational flag register 18 is still set, and when its side still has a
 * tank alive.  A stalemate pays nobody: the guard is the stall timer against
 * the same 5120 that 0x1c766, in the battle-over test, compares it with.
 *
 * The second pass turns the order of death into finishing places.  killist
 * is the roll of the dead in the order they were destroyed -- 0x186b6 appends
 * the dying tank's number at killist[numtank - numlive] and then decrements
 * numlive -- so memchr(), which answers with an index or with n when it finds
 * nothing, gives the tank's position in it.  A tank that is not in the roll
 * survived and finished first, place 0.  The tank that died j-th finished
 * numtank - j - 1, so the first to die comes last; the place is capped at 6
 * because tkranks has seven columns, which is the same seven prnsim.c prints
 * as "how often that tank came first, second, ... seventh".
 *
 * Names coined here, with the evidence:
 *   endbatl 0x1c7a4  this function.  The battle family is rdbatl, batltot,
 *                    batlcur, all committed.
 *   stalltm 0x392aa  the stall timer, and blinktm's naming.  rdstat.c has it
 *                    as "the turn counter"; it is narrower than that.  It is
 *                    cleared at battle start (0x1c46a), bumped once per pass
 *                    over the tanks (0x1c4a2) and cleared again at 0x194de,
 *                    inside a tank opcode with seven call sites, whenever a
 *                    live tank acts.  So it counts passes since the last real
 *                    move, and 5120 of them is a draw.
 *   tmlive  0x392ac  live tanks per side, three words.  Index 0 is the
 *                    unaffiliated pool and 1 and 2 are the two teams, which is
 *                    the low nibble of tkteams[] savesim() packs (prnsim.c).
 *                    0x1c40c counts a tank into tmlive[t + 1] at battle start
 *                    and 0x1c42e into tmlive[0] when it has no team; 0x18694
 *                    decrements tmlive[tkteams[t] & 15] when one dies; and
 *                    0x1c776, 0x1c782 and 0x1c78e read the three words
 *                    separately as the battle-over condition.
 *   numlive   0x392b2  tanks still alive.  Copied out of numtank at 0x1c464,
 *                    decremented at 0x186c0, and <= 1 ends the battle at
 *                    0x1c758.  rdstat.c already describes it, unnamed, as
 *                    "the live tank count 0x392b2".
 *   killist 0x36eee  the dead in the order they died.  Written only at
 *                    0x186b6 and read only here.
 * The three sit inside rdstat.c's 48-byte simstat record, which is why that
 * module can name the whole of it and none of the parts.
 *
 * Flags.  The region's base set plus -@idxadd and -@idx2d.  -@idxadd is
 * tmlive[tkteams[i] & 15]: a hard subscript is added up, not indexed -- but
 * the flag's existing arm only declines the indexed form and leaves the rest
 * to the ordinary path, which for a *scaled* index compiles the shift into
 * the very address register the base then leas over and emits ext.l on an
 * address register.  The one-line extension is in the report.  -@idx2d is
 * tkranks[i][n]++, and prnsim.c needs the same flag for the load side of the
 * same array.
 */
#include "portab.h"

EXTERN WORD INVGet();			/* 0x2cdde -- read a tank register */
EXTERN VOID INVSet();			/* 0x2ce54 -- write a tank register */
EXTERN WORD min();			/* 0x30840 */
EXTERN WORD memchr();			/* 0x308fe -- memchr(s, n, c), an index */

EXTERN WORD stalltm;			/* 0x392aa, passes since anything happened */
EXTERN WORD tmlive[];			/* 0x392ac, live tanks per side */
EXTERN WORD numlive;			/* 0x392b2, live tanks in all */
EXTERN BYTE killist[];			/* 0x36eee, the dead in the order they died */
EXTERN BYTE numtank;			/* 0x38f90, entries in the roster */
EXTERN BYTE numbatl;			/* 0x38f92, battles fought so far */
EXTERN BYTE tkteams[];			/* 0x3901b, team and place, a nibble each */
EXTERN BYTE tkranks[][7];		/* 0x39037, times finished in each place */

VOID endbatl()
{
	WORD	i;
	WORD	n;

	if (stalltm < 5120)
		for (i = 0; i < numtank; i++)
			if (!INVGet(i, 61) && INVGet(i, 18)
			    && tmlive[tkteams[i] & 15])
				INVSet(i, 40, INVGet(i, 40) + 1);
	for (i = 0; i < numtank; i++) {
		n = memchr(killist, numtank - numlive, i);
		if (n >= numtank - numlive)
			n = 0;
		else
			n = min(6, numtank - n - 1);
		tkranks[i][n]++;
	}
	numbatl++;
}
