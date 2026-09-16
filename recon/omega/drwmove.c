#include "portab.h"

EXTERN BYTE ismono;			/* 0x38f8a */
EXTERN BYTE iscolor;			/* 0x392a6 */
EXTERN LONG scrdraw;			/* 0x39270 */
EXTERN WORD curplan;			/* 0x36fe6 */
EXTERN LONG drawadr;			/* 0x3af80 */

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
