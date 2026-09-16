#include "portab.h"
#include "commons.h"
#include "moudraw.h"
#include "mouhide.h"
#include "mourimg.h"
#include "scrcopy.h"
#include "scrinit.h"
#include "string.h"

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
