#include "portab.h"
#include "commons.h"
#include "osbind.h"
#include "rdnsyn.h"
#include "syntax.h"

BOOLEAN rdnsyn(fhandle)
WORD fhandle;
{
	if (Fread(fhandle, nsyndat, NS_SIZE) == NS_SIZE)
		return ((BYTE) -1);
	else
		return (FALSE);
}
