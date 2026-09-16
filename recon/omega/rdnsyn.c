#include "portab.h"
#include "commons.h"
#include "osbind.h"
#include "rdnsyn.h"

BOOLEAN rdnsyn(fhandle)
WORD fhandle;
{
	if (Fread(fhandle, nsyndat, 1024) == 1024)
		return ((BYTE) -1);
	else
		return (FALSE);
}
