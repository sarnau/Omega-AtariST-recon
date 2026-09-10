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

EXTERN VOID memmove_src2dest();
EXTERN VOID mourest();
EXTERN VOID moudraw();

EXTERN BYTE gmleft;
EXTERN BYTE gmright;
EXTERN BYTE ismono;
EXTERN BYTE iscolor;
EXTERN BYTE gmouse[];			/* the installed cursor definition: two bytes of
							   hotspot then the image, walked as words below */
EXTERN WORD msarrow[];
EXTERN WORD mshand[];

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
		memmove_src2dest(mp, mouse, 516);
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
		memmove_src2dest(mouse, gmouse, 516);
	}
	else
	{
		if (ismono || iscolor)
			memmove_src2dest(msarrow, gmouse, 516);
		else
			memmove_src2dest(mshand, gmouse, 516);
	}
	mourest();
	moudraw();
}
