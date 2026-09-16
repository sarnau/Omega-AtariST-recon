#include "portab.h"
#include "commons.h"
#include "optset.h"

VOID optset(bits, on)
WORD	bits;
BYTE	on;
{
	if (on)
		optword |= bits;
	else
		optword &= ~bits;
}
