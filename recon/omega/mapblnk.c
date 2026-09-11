/*
 * MAPBLNK.C - advance the tactical map's blink phase, at 0x22066.
 */
#include "portab.h"

EXTERN LONG timrd();			/* 0x2b094 */
EXTERN WORD INVGet();			/* 0x2cdde */
EXTERN VOID drwblip();			/* 0x21f94 */

EXTERN LONG blinktm;			/* 0x36f3c */
EXTERN BYTE blink;			/* 0x36f3a */
EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN BYTE curtank;			/* 0x390da */

VOID mapblnk()
{
	WORD	i;

	if (timrd() < blinktm)
		return;
	blinktm = timrd() + 30;
	blink = 1 - blink;
	for (i = 0; i < numtank; i++)
		if (INVGet(i, 61))
			drwblip(i);
	for (i = 0; i < numtank; i++)
		if (!INVGet(i, 61))
			drwblip(i);
	drwblip(curtank);
}
