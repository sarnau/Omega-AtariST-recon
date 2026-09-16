#include "portab.h"

EXTERN WORD kbchk();			/* 0x15732 */
EXTERN LONG timrd();			/* 0x2b094 */
EXTERN VOID splanim();			/* 0x284a6 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID sndfrq();			/* 0x2aece */
EXTERN VOID scrflip();			/* 0x29d6c */

EXTERN WORD splicon;			/* 0x34a50 */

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
