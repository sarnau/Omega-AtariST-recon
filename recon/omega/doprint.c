/*
 * DOPRINT.C - the printf formatter and its helpers, at 0x3011c.
 *
 * One module: 0x30156 reaches 0x3011c, 0x30676 and 0x30700 with bsr, and calls
 * itself the same way.  It ends at 0x307a2, where cmd2.c begins.
 */
#include "portab.h"

/*
 * Returns the 1-based position of ch in s, or 0.  The condition codes are
 * saved across the s++ because the comparison is made before the postfix
 * increment is applied.
 */
WORD fmtchr(s, ch)
BYTE *s;
BYTE ch;
{
	WORD i;

	i = 0;
	while (*s && ++i)
		if (*s++ == ch)
			return (i);
	return (0);
}
