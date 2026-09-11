#include "portab.h"

EXTERN WORD optword;

VOID optset(bits, on)
WORD	bits;
BYTE	on;
{
	if (on)
		optword |= bits;
	else
		optword &= ~bits;
}
