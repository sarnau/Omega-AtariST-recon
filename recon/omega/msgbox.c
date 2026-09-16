#include "portab.h"
#include "msgbox.h"
#include "pnltitl.h"
#include "tdraw.h"
#include "tmouse.h"

VOID msgbox(s1, s2, s3, s4)
BYTE *s1;
BYTE *s2;
BYTE *s3;
BYTE *s4;
{
	Tdraw(11990, 12000, 0, 40);
	if (s1)
		pnltitl(11976, 11952, 96, s1);
	if (s2)
		pnltitl(11983, 11952, 96, s2);
	if (s3)
		pnltitl(11990, 11952, 96, s3);
	if (s4)
		pnltitl(11997, 11952, 96, s4);
	Tmouse(0, 4);
}
