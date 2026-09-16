/*
 * PASCNUM.C - a decimal parameter, at 0x2d2b2.
 *
 * Ghidra calls this parser_ascii_to_number.  The value goes back through the
 * pointer masked to seven bits, and the answer says whether the string really
 * was one to three digits and nothing else.
 *
 * Flags: as txtres.c.  This one needed both halves of the indexed-base work:
 * str[i] indexes off a pointer held in a parameter, and the store through
 * *valptr is the -R row that had been sitting below the push-and-pop one.
 */
#include "portab.h"

EXTERN WORD atoi();			/* 0x2fc16 */
EXTERN WORD isdigit();			/* 0x2f408 */

BOOLEAN parsnum(str, valptr)
BYTE *str;
WORD *valptr;
{
	WORD i;

	*valptr = atoi(str) & 0x7f;
	for (i = 0; str[i] && isdigit(str[i]); i++)
		;
	return (str[i] == 0 && i >= 1 && i <= 3);
}
