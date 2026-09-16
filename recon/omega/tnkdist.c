/*
 * TNKDIST.C - 0x1bfee..0x1c120.
 *
 * tnkdist() recomputes the eight DIST registers of one cybertank, and
 * posclr() forgets every hand-placed starting row.
 *
 * The cybertank's register file (tr_reg, the byte array at offset 70 of
 * struct tnkrec) holds the sensor variables the tank language exposes.
 * Eight of them are (X, Y, DIST) triples laid out as three consecutive
 * registers, and distreg[] names the DIST member of each: register n-2 is
 * the X, n-1 the Y, n the range.  The eight, in the table's own order,
 * are 5/6/7, 9/10/11, 13/14/15, 29/30/31, 33/34/35, 48/49/50, 52/53/54
 * and 42/43/44 -- exactly the eight ...X/...Y/...DIST variable triples in
 * the keyword pool at 0x35daa (ALLY, ALLYENEMY, COPY, COPYENEMY, ENEMY,
 * ENEMYHQ, OBJ, OBSTACLE).  Register 22 is the tank's own column and 23
 * its own row, the same pair drwblip.c and explode.c read, so the range
 * stored back is the Chebyshev distance from the tank to the sensed
 * square.  An X register of zero means nothing is sensed, and the range
 * goes to zero.
 *
 * The two abs() operands are written column-first: max() takes the column
 * difference as its first argument and the row difference as its second,
 * and inside each difference the tank's own register is the left operand
 * (c168 -@bopvh evaluates the left call first and parks it on the stack as
 * a long, which is the shape the object has).
 *
 * posrow[] is the per-tank starting row the player picks before a battle,
 * with posrow[i] >= 64 meaning "unplaced"; 0x8b96 fills it and the column
 * twin poscol[] (0x392ca) from registers 23 and 22, and the placement
 * screen at 0x1c120 reads it back.  posclr() is called from 0x4b3c, right
 * before that screen runs.
 */
#include "portab.h"

EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */
EXTERN VOID INVSet();			/* 0x2ce54 -- write a tank's register */
EXTERN WORD abs();			/* 0x3080a */
EXTERN WORD max();			/* 0x30824 */

EXTERN BYTE posrow[];			/* 0x392ba -- chosen starting row */

EXTERN BYTE distreg[];			/* 0x32d20 -- operand.c, which links before this file */

VOID tnkdist(t)
WORD t;
{
	WORD	i;
	WORD	d;

	for (i = 0; distreg[i]; i++) {
		if (INVGet(t, distreg[i] - 2) != 0)
			d = max(abs(INVGet(t, 22) - INVGet(t, distreg[i] - 2)),
				abs(INVGet(t, 23) - INVGet(t, distreg[i] - 1)));
		else
			d = 0;
		INVSet(t, distreg[i], d);
	}
}

VOID posclr()
{
	WORD	i;

	for (i = 0; i < 15; i++)
		posrow[i] = 127;
}
