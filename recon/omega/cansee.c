/*
 * CANSEE.C - the battlefield geometry the simulator shares, at
 * 0x18986..0x18d26.
 *
 * Six link a6 frames and no tail gap, 928 bytes: fldclip 0x18986 (84),
 * stepto 0x189da (92), stpline 0x18a36 (346), cansee 0x18b90 (170),
 * tnkhere 0x18c3a (108) and calcdir 0x18ca6 (128), between the rts at
 * 0x18984 and the link at 0x18d26 that opens committed oprot.c.  Two
 * agents built the two halves independently and the concatenation is
 * byte-identical at 0x18986.  The object emits no .data and no .bss.
 *
 * Not one of the six is an optab leaf.  These are the routines the
 * opcodes are built out of: clip a square to the board, step one square
 * toward a destination, step one square along a straight line, decide
 * whether one square can see another, find the tank standing on a square,
 * and work out the compass heading from one square to another.
 *
 * WHERE THE FILE ENDS, by the strong test: 0x18d26 is a FLAG CONFLICT.
 * Committed oprot.c needs c168 -W and this file is BROKEN by it -- -W puts
 * an ext.w in front of cansee's `return ((BYTE) -1)' (756 bytes for 752).
 * Measured both ways and under the union: no single c168 command line
 * compiles both files.  That is the second boundary this project has
 * settled by flag conflict rather than by adjacency.
 *
 * NAMES.  cansee is scnlock.c's, tnkhere is tnkmove.c's, calcdir is
 * comlink.c's and scnlock.c's, stepto is tnkmove.c's -- all four spelled
 * as those committed files declare them.  fldclip and stpline are coined:
 * fldclip on the battlefield family's own prefix (fldmap, fldset, fldok)
 * and the 63 it clamps to, stpline as stepto plus the line it keeps.
 * Both are shared, not private -- fldclip is called from doscan twice and
 * from dofire, stpline from cansee and from dofire -- so neither belongs
 * to a caller.
 *
 * 0x38f90 IS numtank HERE, not simcpu.  It is read as one BYTE and used
 * as the bound of a walk whose index goes straight into INVGet, which is
 * the roster reading; simcpu[] is the 272-byte image that rdbatl.c and
 * wrtsim.c move as a block, and numtank is its byte 0.  jamscan.c,
 * tnkat.c and cntteam.c make the same call in the same loop shape.
 *
 * WHAT THE GEOMETRY ACTUALLY DOES, and two of these are worth knowing.
 * calcdir compares SIGNS only, never magnitudes: one row north and forty
 * columns east still reads "northeast".  And cansee never tests the
 * square it starts on -- the first thing its loop does is step -- so a
 * tank standing in a wall can see out of it.  The walk is computed from
 * the destination backwards, so stpline's n shrinks on every call.
 *
 * SOURCE FORMS PINNED BY A BYTE.  `dy >> 1' and not `dy / 2', which emits
 * ext.l and divs.  The zero-distance exit is BRACED: unbraced gives one
 * beq.w to the epilogue, braced gives bne.s *+4 / bra.w, which is what
 * 0x18a8a and 0x18b1a have.  cansee's loop is `while ((BYTE) -1)' and not
 * `while (TRUE)' -- portab.h's TRUE is 1 and the image has move.b #-1,
 * the same constant the function returns.
 *
 * BYTE-IDENTICAL: 928 bytes, and identical with nothing masked once every
 * relocation is resolved from the object's own symbol table and
 * relocation stream.  The module's masked skeleton occurs exactly once in
 * the text, and so does every one of the six functions taken alone -- no
 * pins needed, and notably tnkhere does not collide with tnkat 0x20762.
 *
 * FLAGS: the base plus -@idx2d, which is fldmap[r][c] at 0x18be0, the
 * same flag committed tnkmove.c carries for the same expression; without
 * it c168 mis-schedules the 2-D index, loading the column into d0 and
 * then letting the row subtree clobber it.  A full single-flag sweep of
 * all 69 named flags plus the letter flags found -@idx2d alone reaches 0.
 * -@leaidx and -@memarra are inert here and left off.
 */
#include "portab.h"
EXTERN WORD abs();			/* 0x3080a */
EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in the roster */
EXTERN BYTE terrtyp[];			/* 0x32f1e -- terrain code to class */
EXTERN BYTE fldmap[][64];			/* 0x39f0e */


VOID fldclip(row, col)
WORD *row;
WORD *col;
{
	WORD	t;

	t = *row;
	if (t < 0)
		*row = 0;
	else if (t > 63)
		*row = 63;
	t = *col;
	if (t < 0)
		*col = 0;
	else if (t > 63)
		*col = 63;
}

VOID stepto(row, col, drow, dcol)
WORD *row;
WORD *col;
WORD drow;
WORD dcol;
{
	WORD	t;

	t = *row;
	if (t < drow)
		*row += 1;
	else if (t > drow)
		*row -= 1;
	t = *col;
	if (t < dcol)
		*col += 1;
	else if (t > dcol)
		*col -= 1;
}
/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

VOID stpline(sr, sc, r, c, dr, dc)
WORD	sr;
WORD	sc;
WORD	*r;
WORD	*c;
WORD	dr;
WORD	dc;
{
	WORD	dy;
	WORD	dx;
	WORD	n;
	WORD	m;

	dy = abs(sr - dr);
	dx = abs(sc - dc);
	if (dy >= dx) {
		if (!(n = abs(*r - dr))) {
			return;
		}
		n--;
		if (sr < dr)
			*r = dr - n;
		else
			*r = dr + n;
		m = (n * dx + (dy >> 1)) / dy;
		if (sc < dc)
			*c = dc - m;
		else
			*c = dc + m;
	} else {
		if (!(n = abs(*c - dc))) {
			return;
		}
		n--;
		if (sc < dc)
			*c = dc - n;
		else
			*c = dc + n;
		m = (n * dy + (dx >> 1)) / dx;
		if (sr < dr)
			*r = dr - m;
		else
			*r = dr + m;
	}
}

BOOLEAN cansee(r, c, r2, c2)
WORD	r;
WORD	c;
WORD	r2;
WORD	c2;
{
	WORD	sr;
	WORD	sc;
	WORD	t;

	sr = r;
	sc = c;
	while ((BYTE) -1) {
		stpline(sr, sc, &r, &c, r2, c2);
		if (r == r2 && c == c2)
			return ((BYTE) -1);
		t = fldmap[r][c];
		if (t & 128)
			return (0);
		if (terrtyp[t] >= 4)
			return (0);
	}
}

WORD tnkhere(y, x)
WORD	y;
WORD	x;
{
	WORD	i;

	for (i = 0; i < numtank; i++) {
		if (INVGet(i, 23) != y)
			continue;
		if (INVGet(i, 22) != x)
			continue;
		if (INVGet(i, 61) < 0)
			continue;
		return (i);
	}
	return (-1);
}

WORD calcdir(r, c, r2, c2)
WORD	r;
WORD	c;
WORD	r2;
WORD	c2;
{
	WORD	dir;

	if (c == c2) {
		dir = 0;
		if (r < r2)
			dir = 4;
	} else if (c < c2) {
		dir = 2;
		if (r < r2)
			dir++;
		else if (r > r2)
			dir--;
	} else {
		dir = 6;
		if (r < r2)
			dir--;
		else if (r > r2)
			dir++;
	}
	return (dir);
}
