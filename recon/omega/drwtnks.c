/*
 * DRWTNKS.C - draw every cybertank that is inside the tactical map's
 * viewport, at 0x21896.
 */
#include "portab.h"

EXTERN VOID tnkcur();			/* 0x2031a */
EXTERN WORD inview();			/* 0x203b4 */
EXTERN VOID drwtank();			/* 0x2178e */

EXTERN WORD tnkcol;			/* 0x36f36 */
EXTERN WORD tnkhul;			/* 0x36f38 */
EXTERN WORD tnkrow;			/* 0x36f40 */
EXTERN WORD tnkdir;			/* 0x36f42 */
EXTERN BYTE numtank;			/* 0x38f90 */

VOID drwtnks()
{
	WORD	i;

	for (i = 0; i < numtank; i++) {
		tnkcur(i);
		if (inview(tnkrow, tnkcol))
			drwtank(tnkrow, tnkcol, tnkhul, tnkdir, i, 0);
	}
	return;
}
