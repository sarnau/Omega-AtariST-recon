#include "portab.h"
#include "osbind.h"

EXTERN VOID mouhide();			/* 0x2b7e4 */
EXTERN VOID mousave();			/* 0x2b8dc */
EXTERN VOID mourimg();			/* 0x2b932 */
EXTERN VOID moudraw();			/* 0x2b886 */

EXTERN BYTE scrshow;			/* 0x36fbc */
EXTERN LONG scrdraw;			/* 0x39270 */
EXTERN LONG scralt;			/* 0x3afd4 */

VOID scrswap()
{
	scrflip();
}

VOID scrflip()
{
	LONG old;
	WORD msave[128];

	mouhide(-1, -1, -1, -1);
	mousave(msave);
	if (scrshow)
		Setscreen(scralt, scralt, -1);
	else
		Setscreen(scrdraw, scrdraw, -1);
	old = scrdraw;
	scrdraw = scralt;
	scralt = old;
	Vsync();
	mourimg(msave);
	moudraw();
}
