#include "portab.h"

EXTERN BYTE ismono;
EXTERN BYTE iscolor;

EXTERN WORD curplan;
EXTERN LONG drawadr;

WORD numplan()
{
	return (ismono ? 1 : (iscolor ? 4 : 2));
}

VOID setplan(p)
WORD p;
{
	drawadr -= curplan + curplan;
	curplan = p & (ismono ? 0 : (iscolor ? 3 : 1));
	drawadr += curplan + curplan;
}
