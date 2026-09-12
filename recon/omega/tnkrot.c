/*
 * TNKTURN.C - swing a cybertank round to a new facing, at 0x20f16.
 *
 * One function, 218 bytes, one link a6 frame and no tail gap.  Committed
 * drwstep.c already describes the call: the line before 0x21110's own call
 * site (0x18ff4, inside the simulated-CPU move opcode) is 0x20f16(tank,
 * dir), and this routine ends INVSet(tank, 62, dir) -- which is what pinned
 * register 62 as the facing in the first place.  shwtank.c names it "the
 * turn routine" for the same reason.  Four call sites: 0x18d82 and 0x18fe6
 * in the opcode region, 0x20bc4 inside 0x20b44 and 0x21028 inside 0x20ff0.
 *
 * It is the animation, not the bookkeeping.  The register is written once,
 * unconditionally, at the end; everything before it exists only to show the
 * scanner coming round.  tnkcur() (0x2031a) caches the tank's 23/22/19/62 in
 * tnkrow/tnkcol/tnkhul/tnkdir, and if the square is not on the tactical
 * display -- fldvis() (0x20730) -- or the tank is already facing that way,
 * nothing is drawn at all and only the INVSet happens.
 *
 * Otherwise it steps.  0x20e9e takes a heading and a target and returns the
 * heading one notch nearer, clamped to 0..7 at both ends -- drwtank.c
 * documents it -- so "dirstep" here; it is being reconstructed in parallel
 * this round and should give way to whatever that module settles on.  Each
 * notch is drawn by drwtank() (0x2178e) with the *hull* heading left at
 * tnkhul and the scanner at the intermediate value, the erase flag set so
 * the terrain goes down first, and 12 ticks of delay() (0x2095a) -- 160 ms
 * at 75 Hz -- between notches.  The last notch is drawn and then the loop
 * breaks, so there is no trailing delay.
 *
 * The one thing that is not drawing: when the tank being turned is the one
 * the display follows (curtank, 0x390da, a BYTE), each notch also calls
 * 0x20080 with 0.  That routine is a sound-effect selector -- a switch on
 * its argument over calls to play_sound_effect() (0x2f15e, sndplay.c), with
 * Error("no sound effect %d", n) at 0x338cc for the default -- so "sndfx"
 * here.  It is called from 0x1bb26 and from four sites in this region
 * (0x20cca, 0x20d96, 0x20e68 and 0x21068 as well as this one), all of them
 * in flight this round; the name should settle with whichever module ends
 * up defining it.  Which effect 0 sounds like is not decidable from the
 * image; it is simply the one a turn plays.
 *
 * The erase flag is the BYTE-typed (BYTE) -1 that explode.c and the other
 * shwtank callers use -- hence -W, exactly as explode.c needs it.  The
 * break is braced: unbraced it compiles to a single beq to the loop exit
 * and the function comes out 216 bytes, and the original has the
 * skip-branch-plus-bra pair at 0x20fb0/0x20fb2 instead.
 *
 * No string literals are referenced.
 *
 * BYTE-IDENTICAL: 218 bytes, and identical in all 218 after every one of
 * the twelve externals is resolved from the object's own symbol table and
 * relocation stream and patched in -- not merely consistent with the mask.
 * The masked skeleton occurs exactly once in the 0x30b90 text, at 0x20f16.
 *
 * Flags: the baseline plus -W.
 */
#include "portab.h"

EXTERN VOID tnkcur();			/* 0x2031a */
EXTERN WORD fldvis();			/* 0x20730 */
EXTERN WORD dirstep();			/* 0x20e9e */
EXTERN BYTE sndfx();			/* 0x20080 */
EXTERN VOID drwtank();			/* 0x2178e */
EXTERN VOID delay();			/* 0x2095a */
EXTERN VOID INVSet();			/* 0x2ce54 */

EXTERN WORD tnkrow;			/* 0x36f40 */
EXTERN WORD tnkcol;			/* 0x36f36 */
EXTERN WORD tnkhul;			/* 0x36f38 */
EXTERN WORD tnkdir;			/* 0x36f42 */
EXTERN BYTE curtank;			/* 0x390da */

VOID tnkrot(tank, dir)
WORD	tank;
WORD	dir;
{
	WORD	ndir;

	tnkcur(tank);
	if (fldvis(tnkrow, tnkcol) && dir != tnkdir) {
		ndir = dirstep(tnkdir, dir);
		for (;;) {
			if (tank == curtank)
				sndfx(0);
			drwtank(tnkrow, tnkcol, tnkhul, ndir, tank, (BYTE) -1);
			if (ndir == dir) {
				break;
			}
			delay(12L);
			ndir = dirstep(ndir, dir);
		}
	}
	INVSet(tank, 62, dir);
}
