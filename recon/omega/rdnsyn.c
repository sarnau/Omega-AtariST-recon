#include "portab.h"
#include "osbind.h"

EXTERN BYTE *nsyndat;			/* 0x39146 */

BOOLEAN rdnsyn(fhandle)
WORD fhandle;
{
	if (Fread(fhandle, nsyndat, 1024) == 1024)
		return ((BYTE) -1);
	else
		return (FALSE);
}
