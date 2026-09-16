#include "portab.h"
#include "cntteam.h"
#include "commons.h"
#include "lstdraw.h"
#include "roster.h"
#include "selupd.h"
#include "simset.h"
#include "tnkbutn.h"

VOID tnkbutn(b)
WORD b;
{
	WORD i;
	WORD n;

	switch (b) {
	case 0:
		if (cntteam(dstteam) < lists[dstteam].l_max) {
			for (i = n = 0; n <= cursel; i++)
				if (simcpu.tkteams[i] == curlist)
					n++;
			simcpu.tkteams[i - 1] = dstteam;
		}
		selupd();
		lstdraw(curteam);
		lstdraw(0);
		break;
	case 1:
		lstclik(curteam - 1 ? 7 : 8);
		selupd();
		break;
	case 2:
		for (i = 0; i < 15; i++)
			if (simcpu.tkteams[i] == curteam)
				simcpu.tkteams[i] = 0;
		cursel = 0;
		selupd();
		lstdraw(curteam);
		lstdraw(0);
		break;
	}
}
