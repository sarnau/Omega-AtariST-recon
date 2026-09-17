#include "portab.h"
#include "coords.h"
#include "msgbox.h"
#include "pnltitl.h"
#include "tdraw.h"
#include "tile.h"
#include "tmouse.h"

VOID msgbox(s1, s2, s3, s4)
BYTE *s1;
BYTE *s2;
BYTE *s3;
BYTE *s4;
{
	Tdraw(AT_MID(-10), AT_MID(0), TG_ALWAYS, AL_BOX);
	if (s1)
		pnltitl(AT_MID(-24), AT_MID(-48), 96, s1);
	if (s2)
		pnltitl(AT_MID(-17), AT_MID(-48), 96, s2);
	if (s3)
		pnltitl(AT_MID(-10), AT_MID(-48), 96, s3);
	if (s4)
		pnltitl(AT_MID(-3), AT_MID(-48), 96, s4);
	Tmouse(TG_ALWAYS, PTR_BLANK);
}
