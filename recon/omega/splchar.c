#include "portab.h"

EXTERN WORD kbchk();
EXTERN LONG timrd();
EXTERN VOID splanim();
EXTERN VOID Tdraw();
EXTERN VOID sndfrq();
EXTERN VOID scrflip();

EXTERN WORD splicon;

VOID splchar(n, anim)
WORD n;
BYTE anim;
{
	LONG t;

	if (kbchk()) {
		return;
	}
	t = timrd();
	splanim(anim);
	if (n < 0)
		Tdraw(11997, 12000, 0, 8);
	else
		Tdraw(12000, 12000, 0, 0 + n);
	if (n == -2) {
		return;
	}
	if (splicon == n || splicon < 0 || n < 0)
		sndfrq(0, 142, 127);
	else
		sndfrq(0, 568, 127);
	splicon = n;
	scrflip();
	while (t + 1 >= timrd())
		;
	sndfrq(0, 0, 0);
	while (t + 20 > timrd() && !kbchk())
		;
}
