#include "portab.h"

EXTERN BYTE ismono;
EXTERN BYTE iscolor;
EXTERN LONG scrdraw;
EXTERN WORD curplan;
EXTERN LONG drawadr;

VOID drwmove(y, x)
WORD y;
WORD x;
{
	LONG p;

	p = scrdraw;
	if (ismono)
		drawadr = p + y * 80 + (x >> 3);
	else if (iscolor)
		drawadr = p + y * 160 + ((x & ~15) >> 1) + ((x & 8) >> 3)
			 + curplan + curplan;
	else
		drawadr = p + y * 160 + ((x & ~15) >> 2) + ((x & 8) >> 3)
			 + curplan + curplan;
}
