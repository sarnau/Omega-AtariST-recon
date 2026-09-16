#include "portab.h"

EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN BYTE *nsyndat;			/* 0x39146 */

BOOLEAN rdnsyn(fhandle)
WORD fhandle;
{
	if (Fread(fhandle, nsyndat, 1024) == 1024)
		return ((BYTE) -1);
	else
		return (FALSE);
}
