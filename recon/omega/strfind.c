/*
 * STRFIND.C - bounded two-character search, at 0x2e45e.
 *
 * Directly above the copy protection, and the first compiled module after it.
 * Returns the index of the first byte equal to either character, or the length
 * if neither occurs -- the caller uses the length as the not-found marker, so
 * there is no need for a separate sentinel.
 *
 * Flags: the newer-cluster set, as path.c.
 */
#include "portab.h"
#include "strfind.h"

WORD strfindchar(s, n, c1, c2)
register BYTE *s;
register BYTE c1;
register BYTE c2;
register WORD n;
{
	register WORD i;

	for (i = 0; i < n; i++) {
		if (*s == c1 || *s == c2)
			return (i);
		s++;
	}
	return (n);
}

/*
 * An empty function, and the whole of it in the binary is link/unlk/rts.  It
 * sits between this module and the playback loop.  Its one caller is imprint
 * (imprint.c, the jsr at 0x13632), which passes it simname before switching
 * the file selector's directory, so it is a do-nothing hook; it is here because those
 * eight bytes are the last hole in the run above the copy protection.  The
 * name is ours: anything beginning strfind would truncate to the same eight
 * characters as strfindchar and collide with it.
 */
VOID nullproc()
{
}
