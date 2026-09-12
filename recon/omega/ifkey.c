#include "portab.h"

EXTERN VOID simthen();			/* 0x19bcc */
EXTERN WORD toupper();			/* 0x2f494 */

EXTERN BYTE *simpc;			/* 0x36efe */
EXTERN BYTE simkey;			/* 0x392b8 */

VOID keypres()
{
	simthen(simkey);
}

VOID keyeq()
{
	BYTE	c;

	c = *simpc++ & 127;
	if (toupper(simkey) == toupper(c)) {
		simkey = 0;
		simthen((BYTE) -1);
	} else
		simthen(0);
}
