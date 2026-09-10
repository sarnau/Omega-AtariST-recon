#include "portab.h"

EXTERN WORD Fread();
EXTERN BYTE *nsyndat;

BOOLEAN rdnsyn(fhandle)
WORD fhandle;
{
	if (Fread(fhandle, nsyndat, 1024) == 1024)
		return ((BYTE) -1);
	else
		return (FALSE);
}
