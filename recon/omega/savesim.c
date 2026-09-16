/*
 * SAVESIM.C - the .SIM save entry point, at 0x2c9f0.
 *
 * Numbers the tanks within each of the two teams before writing: the low
 * nibble of a team byte is the team, the high nibble the tank's place in it,
 * so the two counters run independently over the same array.
 *
 * This is the module that needed -U.  The kit spills the right operand of a
 * compound assignment to the stack and pops it back; Origin's revision keeps
 * it in a register.  There is no <op>.w (sp)+,Dn anywhere in OMEGA.PRG -- or,
 * and, add and sub all scan to zero over the whole 199568 bytes -- so the
 * stack form is not this compiler's.  The destination address is arithmetic,
 * and arithmetic is done in a data register and moved across with movea.l:
 * moveaw into an address register appears 7 times in the whole image.
 */
#include "portab.h"

EXTERN VOID memset();			/* 0x308d4 */
EXTERN BOOLEAN fileact();			/* 0x2caec */
EXTERN BOOLEAN wrtsim();			/* 0x2c9c8 */

EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN BYTE tkteams[];			/* 0x3901b */
EXTERN BYTE tkranks[];			/* 0x39037 */
EXTERN BYTE numbatl;			/* 0x38f92 */
EXTERN BYTE simname[];			/* 0x38eb2 */

BOOLEAN savesim()
{
	WORD i;
	WORD b;
	WORD c;

	i = 0;
	b = c = 1;
	while (i < numtank) {
		if (tkteams[i] == 1) {
			tkteams[i] |= b << 4;
			b++;
		}
		if (tkteams[i] == 2) {
			tkteams[i] |= c << 4;
			c++;
		}
		i++;
	}
	memset(tkranks, 105, 0);
	numbatl = 0;
	return (fileact(2, simname, 4, wrtsim, (BYTE)-1));
}
