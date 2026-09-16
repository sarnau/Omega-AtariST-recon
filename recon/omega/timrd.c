#include "portab.h"

EXTERN LONG rhz200();			/* 0x2b03a */

EXTERN LONG ghz200;			/* 0x37362 */

LONG timrd()
{
	LONG t;

	t = rhz200() - ghz200;
	return (t + t + t >> 3);
}

WORD tim60s()
{
	return (12000);
}
