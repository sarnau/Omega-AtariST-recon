#include "portab.h"
#include "coords.h"
#include "msgbox6.h"
#include "pnltitl.h"
#include "tdraw.h"
#include "tile.h"
#include "tmouse.h"

VOID msgbox6(s1, s2, s3, s4, s5, s6)
BYTE *s1;
BYTE *s2;
BYTE *s3;
BYTE *s4;
BYTE *s5;
BYTE *s6;
{
	Tdraw(AT_MID(-10), AT_MID(0), TG_ALWAYS, AL_BOX);
	if (s1)
		pnltitl(AT_MID(-24), AT_MID(-48), 96, s1);
	if (s2)
		pnltitl(AT_MID(-19), AT_MID(-48), 96, s2);
	if (s3)
		pnltitl(AT_MID(-14), AT_MID(-48), 96, s3);
	if (s4)
		pnltitl(AT_MID(-9), AT_MID(-48), 96, s4);
	if (s5)
		pnltitl(AT_MID(-4), AT_MID(-48), 96, s5);
	if (s6)
		pnltitl(AT_MID(1), AT_MID(-48), 96, s6);
	Tmouse(TG_ALWAYS, PTR_BLANK);
}
