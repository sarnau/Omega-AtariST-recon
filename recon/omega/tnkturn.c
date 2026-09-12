/*
 * TNKTURN.C - swing a cybertank's chassis round to a new heading, at 0x20ff0.
 *
 * One function, 288 bytes, one link a6,#-2 frame and no tail gap.  It is the
 * chassis half of a pair: 0x20f16, twenty-two bytes below the end of this
 * one, is the same routine for the scanner and ends INVSet(tank, 62, dir),
 * while this one ends INVSet(tank, 19, dir) and only carries 62 along when
 * told to.  Register 19 is the hull heading and 62 the scanner facing, the
 * pair tnkcur() (0x2031a) caches in tnkhul / tnkdir and drwtank() (0x2178e)
 * turns into its two overlaid glyph banks.
 *
 * Two call sites, both passing a BYTE TRUE for the third argument:
 *   0x18e04  the simulated-CPU opcode at 0x18da0.  It masks its operand with
 *            7, calls 0x185b4, calls this with 0x36f02 -- the tank the
 *            simulator is running -- and then writes the heading into the
 *            live tank's own register file.  The opcode immediately above
 *            it, ending at 0x18d9e, does exactly the same through 0x20f16
 *            instead.  Those two are OCPL's TURN and ROTATE: the
 *            keyword table at 0x35f00 has TURN (0x36238), ROTATE (0x36184),
 *            FACE, LOCK / UNLOCK / LOCKED, and this is the one that moves the
 *            chassis.
 *   0xbce8   the same thing from the editor side, shwtank-style: turn
 *            curtank, then INVSet() the register it came from.
 *
 * The third argument is "bring the turret round with it".  When it is set the
 * turret is first walked to the chassis's *current* heading by 0x20f16, then
 * both are drawn at the same heading every frame, and both registers are
 * written at the end; when it is clear the turret keeps its own facing and
 * only register 19 moves.  Both call sites want the locked behaviour, so the
 * argument is a constant (BYTE) -1 at each of them -- the same BYTE TRUE the
 * four two-argument shwtank() sites build.
 *
 * The animation is the standard one for this group: nothing at all unless
 * fldvis() (0x20730) says the tank's square is in the 9x9 tactical viewport,
 * then one notch per pass -- 0x20e9e turns a heading one step toward another
 * the short way round and wraps at 0..7, so it is dirstep here -- a redraw
 * through drwtank(), and delay(20L) between frames.  0x20f16 uses 12 for the
 * turret; the chassis is the slower of the two.  0x20080, a sound-effect
 * selector whose cases 1 and 2 are two variants of effect 12, gets 1 here and
 * 0 from the turret turn, and only when the tank being turned is the one the
 * display is following.
 *
 * dirstep (0x20e9e), tnkrot (0x20f16) and sndfx (0x20080) are my names --
 * no committed module names any of the three -- and should give way to
 * whatever their own modules settle on.
 *
 * No string literals are referenced.
 *
 * Flags: the baseline plus -Q, for the ?: handed straight to drwtank() as an
 * argument (the original works it out in d0 and pushes once past the join),
 * and -W, for the (BYTE) -1: the constant is promoted with an ext.w once it
 * is in d0 rather than being folded, which is what tnkmov.c and explode.c
 * need for the same argument to shwtank().  The trailing return; is the nop
 * at 0x2110a -- the function ends on a conditional call, so the skip needs
 * something to land on.
 */
#include "portab.h"

EXTERN VOID tnkcur();			/* 0x2031a -- cache a tank's 23/22/19/62 */
EXTERN WORD fldvis();			/* 0x20730 -- square visible in the close view */
EXTERN VOID tnkrot();			/* 0x20f16 -- the same turn for the turret */
EXTERN WORD dirstep();			/* 0x20e9e -- one notch of a heading, wrapped */
EXTERN VOID sndfx();			/* 0x20080 -- play one of the tank effects */
EXTERN VOID drwtank();			/* 0x2178e -- paint one tank on the field */
EXTERN VOID delay();			/* 0x2095a -- spin for n ticks */
EXTERN VOID INVSet();			/* 0x2ce54 -- write a tank register */

EXTERN WORD tnkrow;			/* 0x36f40 -- register 23 of the cached tank */
EXTERN WORD tnkcol;			/* 0x36f36 -- register 22 */
EXTERN WORD tnkhul;			/* 0x36f38 -- register 19, the hull heading */
EXTERN WORD tnkdir;			/* 0x36f42 -- register 62, the turret facing */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */

VOID tnkturn(tank, dir, turret)
WORD	tank;
WORD	dir;
BYTE	turret;
{
	WORD	h;

	tnkcur(tank);
	if (fldvis(tnkrow, tnkcol)) {
		if (turret)
			tnkrot(tank, tnkhul);
		if (tnkhul != dir) {
			h = dirstep(tnkhul, dir);
			for (;;) {
				if (tank == curtank)
					sndfx(1);
				drwtank(tnkrow, tnkcol, h, turret ? h : tnkdir, tank, (BYTE) -1);
				if (h == dir) {
					break;
				}
				delay(20L);
				h = dirstep(h, dir);
			}
		}
	}
	INVSet(tank, 19, dir);
	if (turret)
		INVSet(tank, 62, dir);
	return;
}
