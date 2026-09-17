/*
 * MOUSE.C - the mouse-shape pair at 0x2bb5e.
 *
 * mouflag reports whether either click flag is still unconsumed.  moudef
 * installs a cursor definition: a caller's shape is copied into a frame
 * buffer, its first sixteen image words are inverted, and the result is
 * compared word for word against the shape already installed -- an identical
 * shape is left alone, so the cursor is not redrawn for nothing.  A null
 * pointer selects one of the two built-in shapes by screen resolution.
 */
#include "portab.h"
#include "commons.h"
#include "kclick.h"
#include "moudraw.h"
#include "mouplot.h"
#include "mouse.h"
#include "string.h"

BOOLEAN mouflag()
{
	return(!gmleft || !gmright);
}

VOID moudef(mp)
WORD *mp;
{
	WORD mouse[258];
	WORD *dp;
	WORD *sp;
	WORD i;

	if (mp)
	{
		memmove_src2dest(mp, mouse, sizeof(mouse));
		i = 0;
		dp = &mouse[2];
		while (i < 16)
		{
			*dp++ ^= -1;
			i++;
		}
		dp = gmouse;
		sp = mouse;
		i = 258;
		while (*dp++ == *sp++ && --i > 0)
			;
		if (!i)
		{
			return;
		}
		memmove_src2dest(mouse, gmouse, sizeof(gmouse));
	}
	else
	{
		if (ismono || iscolor)
			memmove_src2dest(msarrow, gmouse, sizeof(gmouse));
		else
			memmove_src2dest(mshand, gmouse, sizeof(gmouse));
	}
	mourest();
	moudraw();
}
