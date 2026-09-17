#include "portab.h"
#include "coords.h"
#include "kbwait.h"
#include "scrflip.h"
#include "sndfrq.h"
#include "sndload.h"
#include "splanim.h"
#include "splchar.h"
#include "tdraw.h"
#include "tile.h"
#include "timrd.h"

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
		Tdraw(AT_MID(-3), AT_MID(0), TG_ALWAYS, OM_LOGO);
	else
		Tdraw(AT_MID(0), AT_MID(0), TG_ALWAYS, OM_TANK + n);
	if (n == OM_DRAWLOGO) {
		return;
	}
	if (splicon == n || splicon < 0 || n < 0)
		sndfrq(SV_A, NOTE_A5, SND_FULL);
	else
		sndfrq(SV_A, NOTE_A3, SND_FULL);
	splicon = n;
	scrflip();
	while (t + 1 >= timrd())
		;
	sndfrq(SV_A, 0, SND_OFF);
	while (t + 20 > timrd() && !kbchk())
		;
}
