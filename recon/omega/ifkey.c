#include "portab.h"
#include "commons.h"
#include "ctype.h"
#include "ifkey.h"
#include "operand.h"
#include "simthen.h"

VOID keypres()
{
	simthen(simstat.simkey);
}

VOID keyeq()
{
	BYTE	c;

	c = *simpc++ & 127;
	if (toupper(simstat.simkey) == toupper(c)) {
		simstat.simkey = 0;
		simthen((BYTE) -1);
	} else
		simthen(0);
}
