/*
 * FLDDIR.C - the compass heading from one battlefield square to another,
 * at 0x20a52.
 *
 * 112 bytes, one link a6 frame, no tail gap.  It is not the head of a module:
 * its only caller is 0x20bae, inside the 858-byte routine at 0x20b44 that
 * carries "Bad Shot from %d,%d to %d,%d", and the other three singly-called
 * routines above that one (0x20984, 0x209c2, 0x20ac2) are called from 0x20d7c,
 * 0x20dba and 0x20e06 -- inside the same routine.  All four are its helpers.
 *
 * Both squares go through fldxy(), so the comparison is made on viewport
 * pixel corners rather than on the squares themselves; fldxy() is affine and
 * monotone in both axes, so the answer is the same either way.  dirto()
 * (0x158ca) is the generic eight-way test and answers 1..8 clockwise from
 * north-east, with 8 for due north and -1 for the same point; this turns that
 * into the game's own heading convention, 0..7 clockwise from north, keeping
 * -1 for "nowhere".
 *
 * Flags: the round's base set plus -M and -@relzcall.  -M is what makes the
 * assignment used as a test store and then tst rather than trust the store's
 * own flags -- the caller's own `(dir = flddir(...)) < 0' at 0x20bb4 is the
 * plain -M shape.  -@relzcall extends that to an equality, which -M alone
 * excludes: see the note in cskels.c on ctrel01v.
 */
#include "portab.h"
#include "commons.h"
#include "flddir.h"
#include "fldxy.h"
#include "rand.h"

WORD flddir(row, col, trow, tcol)
WORD row;
WORD col;
WORD trow;
WORD tcol;
{
	WORD dir;
	WORD y;
	WORD x;
	WORD ty;
	WORD tx;

	fldxy(row, col, &y, &x);
	fldxy(trow, tcol, &ty, &tx);
	if ((dir = dirto(y, x, ty, tx)) == 0)
		dir--;
	if (dir == DIR_COUNT)
		dir = DIR_N;
	return (dir);
}
