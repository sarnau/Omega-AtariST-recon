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

EXTERN VOID memmove_src2dest();			/* 0x30894 */
EXTERN VOID mourest();			/* 0x2b16c */
EXTERN VOID moudraw();			/* 0x2b886 */

EXTERN BYTE gmleft;			/* 0x37338 */
EXTERN BYTE gmright;			/* 0x3712c */
EXTERN BYTE ismono;			/* 0x38f8a */
EXTERN BYTE iscolor;			/* 0x392a6 */
EXTERN BYTE gmouse[];			/* the installed cursor definition: two bytes of
							   hotspot then the image, walked as words below */
EXTERN WORD msarrow[];			/* 0x35546 */
EXTERN WORD mshand[];			/* 0x3532a */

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
