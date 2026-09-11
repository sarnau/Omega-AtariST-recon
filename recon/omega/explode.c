/*
 * EXPLODE.C - blow up one cybertank on the battlefield, at 0x213ca.
 *
 * One function, 374 bytes, one link a6 frame and no tail gap.
 *
 * The one call site is 0x1b868, inside the loop at 0x1b80e that walks every
 * tank in the simulation (0x36f02 against numtank at 0x38f90).  For each tank
 * still alive -- register 61 of the tank block, the "is this tank alive"
 * property the blip painter at 0x21f94 tests -- it writes -1 into that
 * register and then calls this function with the tank's number and
 * (BYTE) -1, so the flag argument is "the tank is gone for good".
 *
 * What it does with the flag:
 *
 *   The tank's square comes from its own registers: INVGet(tank, 23) is the
 *   row and INVGet(tank, 22) the column, which is the pair the tank finder
 *   at 0x20762 scans for.  With the flag set the square becomes terrain 81 --
 *   wreckage -- unless its terrain class says 2, and with the flag clear it
 *   is written back as it stands.  Either way the write goes through fldset()
 *   at 0x208b6, which bounds the code to 0..95, restores bit 7 if a tank is
 *   still standing there and repaints.
 *
 *   The terrain class comes from the 96-byte table at 0x32f1e, indexed by the
 *   terrain code exactly as terrcol (0x337f6) is: values 0..6, with class 2
 *   covering codes 44..52 and 70..71.  Those squares are left alone, so they
 *   are the ones wreckage cannot be laid on.
 *
 *   Then, if the square is on the display -- fldvis() at 0x20730, which is
 *   "the map is not suppressed and inview(row, col)" -- the explosion is
 *   drawn: five times over, tile 81 on the square, a sixth of a second, the
 *   tank redrawn by 0x2174c, another sixth.  delay() at 0x2095a takes 75 Hz
 *   ticks as a long and idles until timrd() reaches them, so 6 is 80 ms.
 *   fldxy() and the Tdraw(sy, sx, 3, tile) call are the pair drwstrt.c uses
 *   for the start markers, group 3 being the battlefield tile set.  Finally,
 *   when the flag is set, the square is painted with the terrain it now has,
 *   which erases the tank the last pass of the loop drew.
 *
 * i does double duty -- the tile fldset() is given, then the loop counter.
 * The frame is five words and the object reuses -2 for both, so the source
 * does too.
 *
 * No string literals are referenced.
 *
 * Flags: the baseline, plus -W for the (BYTE) -1 handed to 0x2174c, -@idx2d
 * for fldmap[y][x] as mapcell.c has it, and -@idxadd, which is new: see the
 * report.  d(An,Dn.w) is for a real base and a plain subscript, and neither
 * half here is one -- the row address has to be worked out and the terrain
 * class's subscript is itself a load -- so the original adds both addresses
 * up and dereferences them with no index at all.
 */
#include "portab.h"

EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID fldxy();			/* 0x20518 */
EXTERN WORD fldvis();			/* 0x20730 */
EXTERN VOID fldset();			/* 0x208b6 */
EXTERN VOID delay();			/* 0x2095a */
EXTERN VOID shwtank();			/* 0x2174c */
EXTERN WORD INVGet();			/* 0x2cdde */

EXTERN BYTE terrtyp[];			/* 0x32f1e -- terrain code to class */
EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

VOID explode(tank, crater)
WORD	tank;
BYTE	crater;
{
	WORD	i;
	WORD	y;
	WORD	x;
	WORD	sy;
	WORD	sx;

	y = INVGet(tank, 23);
	x = INVGet(tank, 22);
	if (crater && terrtyp[fldmap[y][x] & 0x7f] != 2)
		i = 81;
	else
		i = fldmap[y][x] & 0x7f;
	fldset(y, x, i);
	if (fldvis(y, x)) {
		fldxy(y, x, &sy, &sx);
		for (i = 0; i < 5; i++) {
			Tdraw(sy, sx, 3, 81);
			delay(6L);
			shwtank(tank, (BYTE) -1);
			delay(6L);
		}
		if (crater)
			Tdraw(sy, sx, 3, fldmap[y][x] & 0x7f);
	}
}
