#include "portab.h"

EXTERN VOID mouhide();
EXTERN VOID memmove_src2dest();
EXTERN VOID mourimg();
EXTERN VOID moudraw();

EXTERN BYTE scrshow;
EXTERN LONG scrdraw;
EXTERN LONG scralt;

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
