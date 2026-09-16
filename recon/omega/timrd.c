#include "portab.h"
#include "kclick.h"
#include "timer.h"
#include "timrd.h"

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
