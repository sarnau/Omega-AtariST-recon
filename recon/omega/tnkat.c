/*
 * TNKAT.C - which cybertank is standing on this battlefield square, at
 * 0x20762.
 *
 * One function, 112 bytes, one link a6 frame and no tail gap.  It walks the
 * tank roster and returns the index of the tank whose square is (y, x),
 * plus one, or zero for none.  The "plus one" is what lets zero mean "no
 * tank", and the committed callers say so in as many words: mapcell.c tests
 * tnkat(y, x) == curtank + 1 and fldok.c tests tnkat(y, x) - 1 != t.
 *
 * A tank's square is its own register pair -- 23 is the row and 22 the
 * column, the pair explode.c, drwblip.c, tnkmov.c and shwtank.c all name --
 * so the scan is three INVGet() calls per tank against numtank (0x38f90,
 * a BYTE, and also simcpu[0]).  The argument order follows: 8(a6) is the
 * row and 10(a6) the column, which is how every call site pushes it, and
 * two of them go on to index fldmap with that same first argument shifted
 * left six.
 *
 * Four callers:
 *   0x20832  the square repainter at 0x207d2.  It keeps the result and, when
 *            it is non-zero, calls shwtank(--t, TRUE) at 0x20870 -- the
 *            predecrement that turns the answer back into a tank number.
 *   0x2091a  the terrain setter at 0x208b6, as a plain condition: a non-zero
 *            answer is what makes it put bit 7 back into the cell it is
 *            about to write.
 *   0x2193a  fldok(), as tnkat(y, x) - 1 != t.
 *   0x2215c  mapcell(), as tnkat(y, x) == curtank + 1.
 *
 * Register 61, and it does skip the dead.  The third test is INVGet(i, 61)
 * signed against zero (tstw / blts at 0x207a8), so a tank whose 61 is
 * negative is passed over as though it were not there.  That is the reading
 * explode.c and drwtank.c have: explode.c's caller writes -1 into 61 when a
 * tank is destroyed, and drwtank.c returns without drawing anything when
 * INVGet(t, 61) < 0.  drwblip.c tests the same register as a plain boolean
 * (if (INVGet(n, 61))) and treats "set" as a colour selector, painting those
 * tanks first and underneath the rest; the two are NOT equivalent, because 61
 * also takes 1 -- simkill.c has SELF DESTRUCT and tnkhurt() writing it -- so a
 * tank hit but not yet blown up is "set" for drwblip.c while still occupying
 * its square here.  The signed test here is the stricter
 * one, and it is the right one for this question -- a wreck no longer
 * occupies its square as far as movement and repainting are concerned.
 *
 * Note that the test comes last, after both coordinates have matched, so a
 * destroyed tank still costs three INVGet() calls; the author did not hoist
 * it.
 *
 * The return is written ++i, not i + 1: the object increments the local in
 * place and then loads it (addqw #1,-2(a6) / movew -2(a6),d0), where i + 1
 * would load and then addq into the register.  The same idiom, in reverse,
 * is at the 0x20832 call site.
 *
 * The three failing tests each branch to the loop's own increment, which is
 * an unbraced continue; an if of three && operands would compile to the same
 * bytes, since the body ends in a return and its skip target is that same
 * increment.  Nothing in the object separates them.
 *
 * No string literals are referenced.
 *
 * Flags: the baseline, unchanged.
 *
 * With INVGet and numtank resolved to their real addresses, all 112 bytes
 * equal the image, and the masked skeleton occurs exactly once in the
 * 0x30b90-byte text, at 0x20762.
 */
#include "portab.h"
#include "commons.h"
#include "invget.h"
#include "tnkat.h"
#include "tnkrec.h"

WORD tnkat(y, x)
WORD	y;
WORD	x;
{
	WORD	i;

	for (i = 0; i < simcpu.numtank; i++) {
		if (INVGet(i, R_TANKY) != y)
			continue;
		if (INVGet(i, R_TANKX) != x)
			continue;
		if (INVGet(i, R_ISDEAD) < DEAD_NO)
			continue;
		return (++i);
	}
	return (0);
}
