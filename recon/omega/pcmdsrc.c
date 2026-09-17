/*
 * PCMDSRC.C - finding a command by name, at 0x2d518.
 *
 * Ghidra calls this parser_cmd_bsearch_cmd_index.  A binary search of the
 * sorted command table, and then one more strcmp: falling out of the loop
 * means lo is where the name would go, not that it is there, so the last
 * comparison is what separates a hit from a miss.
 *
 * The tail is `||' with a bare truth test.  Written as `&&' the two blocks
 * swap over -- the original has the -1 first, at 0x2d5ac -- and written
 * `!= 0' it gains a tst.w the original does not have, since it branches on
 * the flags the jsr left behind.
 *
 * Flags: as txtres.c.  This is the function that showed -B miscompiling a
 * statically based indexed load, and the one the widened indexed-base gate
 * was needed for.
 */
#include "portab.h"
#include "pcmdsrc.h"
#include "string.h"
#include "tokens.h"
#include "txtres.h"

WORD bsrchcm(str)
BYTE *str;
{
	WORD lo, mid, hi, rc;

	lo = 0;
	hi = NTOKEN;
	while (lo < hi) {
		mid = (lo + hi) >> 1;
		rc = strcmp(cmdtab[mid], str);
		if (rc < 0)
			lo = mid + 1;
		else if (rc > 0)
			hi = mid;
		else
			return (mid);
	}
	if (lo >= NTOKEN || strcmp(cmdtab[lo], str))
		return (-1);
	return (lo);
}
