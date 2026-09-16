#include "portab.h"
#include "kclick.h"
#include "mouplot.h"
#include "mourimg.h"

VOID mourimg(mp)
WORD *mp;
{
	if (gmdrawn > 0)
		moudsp(FALSE, mp ? mp : gmimage);
}
