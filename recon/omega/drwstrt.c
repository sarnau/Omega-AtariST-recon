/*
 * DRWSTRT.C - mark both teams' start squares on the battlefield, at 0x2220a.
 */
#include "portab.h"

EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN WORD inview();			/* 0x203b4 */
EXTERN VOID fldxy();			/* 0x20518 */

EXTERN BYTE strty[];			/* 0x39033 */
EXTERN BYTE strtx[];			/* 0x39035 */

VOID drwstrt()
{
	WORD y;
	WORD x;
	WORD sy;
	WORD sx;
	WORD i;

	for (i = 0; i < 2; i++) {
		y = strty[i];
		x = strtx[i];
		if (y && x && inview(y, x)) {
			fldxy(y, x, &sy, &sx);
			Tdraw(sy, sx, 3, 83);
		}
	}
}
