#include "portab.h"

EXTERN VOID mouhide();			/* 0x2b7e4 */
EXTERN VOID memmove_src2dest();			/* 0x30894 */
EXTERN VOID mourimg();			/* 0x2b932 */
EXTERN VOID moudraw();			/* 0x2b886 */

EXTERN BYTE scrshow;			/* 0x36fbc */
EXTERN LONG scrdraw;			/* 0x39270 */
EXTERN LONG scralt;			/* 0x3afd4 */

VOID scrcopy()
{
	mouhide(-1, -1, -1, -1);
	if (scrshow)
		memmove_src2dest(scrdraw, scralt, 32000);
	else
		memmove_src2dest(scralt, scrdraw, 32000);
	mourimg(NULLPTR);
	moudraw();
}
