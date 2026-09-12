/*
 * SIMVAL.C - the battle-status panel's value multiplexer, at 0x1c8e6.
 *
 * One 94-byte function, a c068 compare-chain switch over a WORD selector.
 * Its five callers are all in the battle-status panel, far above it in the
 * text: 0x598a passes 3, 0x6280 passes 0, 0x657e passes 1, 0x658e passes 2
 * and 0x679c passes 3.  0x6024 is the panel's redraw step, which caches the
 * last value it drew for item n in the byte array at 0x38f04 and redraws
 * only when the answer has changed -- so this is "read display value n",
 * and case 3 is the reset the panel does when it starts over.
 *
 * The three globals are fields of the 48-byte simulation-status record at
 * 0x392aa that committed rdstat.c (0x1fffc) reads in one Fread as simstat[]
 * and that its write twin at 0x1c944 writes back.  rdstat.c already calls
 * 0x392b2 "the live tank count", so numlive is its name, not a new one:
 * 0x1c46a copies numtank into it at battle start, 0x186c0 decrements it as
 * each dead tank is appended to the kill list at 0x36eee (indexed by
 * numtank - numlive), and 0x1c754 ends the battle when it falls to 1.
 * delrow/delcol are coined.  They are the relative position of whatever
 * the tank now being watched last detected: the scan opcode at 0x18e22
 * stores tgtx - myx and tgty - myy into them, and the look opcode at
 * 0x1aa02 does the same from the tank record's own x/y at +22 and +23 --
 * both only while 0x36f02 == 0x390da, i.e. only for the displayed tank.
 * Which of the pair is x is fixed by the panel, not by those two writers:
 * 0x65fe passes value 1 first and value 2 second to the blip drawer at
 * 0x5e1a, whose two arguments reach fillrec (0x29626) as x1 and y1.  So
 * 0x392b4 is the x delta.  (Ghidra calls the pair enemyDistY/enemyDistX,
 * in the other order; the fillrec argument order is what decides it.)
 *
 * The assignment in case 3 is written as a chain because the original loads
 * the zero into d0 once and stores it twice, delcol first: `delrow =
 * delcol = 0;'.  Two separate statements would clr both in memory.
 *
 * Flags: the group baseline, plus c068 -Z (the chain opens with cmp #0,R0
 * and not tst) and as68 -c (see the toolchain patch beside this file: the
 * four branches that span a case label stay word where the two that do not
 * shorten).  Everything in CGFLAGS is byte-neutral in a function this
 * small; -q and -s are not.
 */
#include "portab.h"

EXTERN WORD numlive;			/* 0x392b2, tanks still alive */
EXTERN WORD delrow;			/* 0x392b4 */
EXTERN WORD delcol;			/* 0x392b6 */

WORD simval(which)
WORD which;
{
	switch (which) {
	case 0:
		return (numlive);
	case 1:
		return (delrow);
	case 2:
		return (delcol);
	case 3:
		delrow = delcol = 0;
		break;
	}
	return (0);
}
