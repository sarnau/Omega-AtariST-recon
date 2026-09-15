#include "portab.h"

EXTERN LONG rhz200();

EXTERN LONG ghz200;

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
