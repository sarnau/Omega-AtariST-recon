#include "portab.h"

EXTERN WORD optword;			/* 0x39278 */

VOID optset(bits, on)
WORD	bits;
BYTE	on;
{
	if (on)
		optword |= bits;
	else
		optword &= ~bits;
}
